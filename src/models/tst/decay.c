// tst: model_decay, bones in a part's flesh and the flesh rotted off them, then what's left tossed on the floor
//  - a head with an eye painted in it: its bone all inside its flesh, none in its eye
//  - a head and a limb alive: no bone on their outsides, the limb's joints wider than its shaft
//  - decay 0 leaves it whole, 50 takes about half its flesh, 100 all of it: its bones every one still there
//  - its eye's socket dark; tossed, the same bones on the floor
//  - run: bash bsh/tst.sh model_decay
#define tst_decay_depth 5
#define tst_decay_flesh 1
#define tst_decay_eye 2
#define tst_decay_dark 7

static void tst_decay_count(const VoxelNode* voxels, int* counts, int* lowest) {
    const byte n = octree_size(tst_decay_depth);
    memset(counts, 0, 256 * sizeof(int));
    *lowest = n;
    for (byte x = 0; x < n; x++) for (byte y = 0; y < n; y++) for (byte z = 0; z < n; z++) {
        const byte voxel = getv_VoxelNode(voxels, tst_decay_depth, (byte3) { x, y, z });
        counts[voxel]++;
        *lowest = voxel ? int_min(*lowest, y) : *lowest;
    }
}

static inline int tst_decay_bones(const int* counts) {
    return counts[3] + counts[4] + counts[5] + counts[6] + counts[tst_decay_dark];
}

// bones with air beside them
static int tst_decay_bare(const VoxelNode* voxels) {
    const byte n = octree_size(tst_decay_depth);
    int bare = 0;
    for (byte x = 0; x < n; x++) for (byte y = 0; y < n; y++) for (byte z = 0; z < n; z++) {
        byte is_bare = 0;
        for (byte side = 0; side < 6; side++) {
            const int3 p = int3_add((int3) { x, y, z }, block_side_way(side));
            is_bare |= p.x < 0 || p.y < 0 || p.z < 0 || p.x >= n || p.y >= n || p.z >= n ||
                !getv_VoxelNode(voxels, tst_decay_depth, (byte3) { p.x, p.y, p.z });
        }
        bare += is_bare && getv_VoxelNode(voxels, tst_decay_depth, (byte3) { x, y, z }) >= 3;
    }
    return bare;
}

// the bone across a limb at y
static int tst_decay_across(const VoxelNode* voxels, byte y) {
    int bones = 0;
    for (byte x = 0; x < octree_size(tst_decay_depth); x++) {
        bones += getv_VoxelNode(voxels, tst_decay_depth, (byte3) { x, y, 16 }) >= 3;
    }
    return bones;
}

static void tst_decay_limb_check() {
    VoxelNode voxels;
    create_VoxelNode(&voxels);
    uint random = 7;
    for (byte x = 10; x < 22; x++) for (byte y = 0; y < 32; y++) for (byte z = 10; z < 22; z++) {
        set_VoxelNode(&voxels, tst_decay_depth, (byte3) { x, y, z }, tst_decay_flesh);
    }
    build_vox_bones(&voxels, tst_decay_depth, (byte2) { 3, 6 }, &random);
    const int bare = tst_decay_bare(&voxels), joint = tst_decay_across(&voxels, 4), shaft = tst_decay_across(&voxels, 16);
    zox_tst_check(!bare, "a limb's [%i] bones show", bare);
    zox_tst_check(shaft && joint > shaft, "a limb's joint is [%i] across, its shaft [%i]", joint, shaft);
    collapse_VoxelNode(&voxels);
}

void zox_tst_model_decay_check(ecs* world) {
    tst_decay_limb_check();
    byte is_bone[256] = { 0 };
    memset(is_bone + 3, 1, 4);
    int alive[256], bones = 0, eye = 0, lowest = 0;
    for (byte percent = 0; percent <= 100; percent += 50) {
        VoxelNode voxels;
        create_VoxelNode(&voxels);
        uint random = 7;
        voctree_fill_ellipsoid(&voxels, tst_decay_depth, tst_decay_flesh, (byte3) { 16, 18, 16 }, (byte3) { 18, 20, 18 });
        const byte n = octree_size(tst_decay_depth);
        for (byte x = 13; x < 17; x++) for (byte y = 18; y < 22; y++) for (byte z = 16; z < n; z++) {
            if (getv_VoxelNode(&voxels, tst_decay_depth, (byte3) { x, y, z })) {
                set_VoxelNode(&voxels, tst_decay_depth, (byte3) { x, y, z }, tst_decay_eye);
            }
        }
        build_vox_bones(&voxels, tst_decay_depth, (byte2) { 3, 6 }, &random);
        int counts[256];
        if (!percent) {
            tst_decay_count(&voxels, alive, &lowest);
            bones = tst_decay_bones(alive);
            eye = alive[tst_decay_eye];
            zox_tst_check(!tst_decay_bare(&voxels), "[%i] of a living head's bones show", tst_decay_bare(&voxels));
            zox_tst_check(bones > 500 && eye > 50 && alive[tst_decay_flesh] > 500, "[%i] bone, [%i] eye, [%i] flesh", bones, eye, alive[tst_decay_flesh]);
        }
        build_vox_decay(&voxels, tst_decay_depth, is_bone, tst_decay_dark, percent, &random);
        tst_decay_count(&voxels, counts, &lowest);
        const int flesh = counts[tst_decay_flesh] + counts[tst_decay_eye], was = alive[tst_decay_flesh] + eye;
        const int gone = 100 * (was - flesh) / was;
        zox_tst_check(tst_decay_bones(counts) == bones, "decayed [%i], [%i] of [%i] bones", percent, tst_decay_bones(counts), bones);
        zox_tst_check(percent % 100 ? gone >= percent && gone < percent + 10 : gone == percent, "decayed [%i], [%i] gone", percent, gone);
        zox_tst_check(percent ? counts[tst_decay_dark] > 0 : !counts[tst_decay_dark], "decayed [%i], [%i] dark", percent, counts[tst_decay_dark]);
        if (percent == 100) {
            const byte socket = getv_VoxelNode(&voxels, tst_decay_depth, (byte3) { 14, 19, 22 });
            build_vox_toss(&voxels, tst_decay_depth, 1, &random);
            tst_decay_count(&voxels, counts, &lowest);
            zox_tst_check(!socket, "its socket's filled by [%i]", socket);
            zox_tst_check(!lowest, "tossed, it's [%i] over the floor", lowest);
            zox_tst_check(int_abs(tst_decay_bones(counts) - bones) * 10 < bones, "tossed, [%i] of [%i] bones", tst_decay_bones(counts), bones);
        }
        collapse_VoxelNode(&voxels);
    }
}
