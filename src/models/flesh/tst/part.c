// tst: flesh_part, a body's 17 parts each made alone (ModelPart) are the whole body: every voxel of it is in one of them, in one only, of the same colour and bone. A limb's part ends flat,
//  none of it before its joint. Cut from the whole (sys/cut.c) each is the same as made alone
//  - run: bash bsh/tst.sh flesh_part --module models
// a small person's flesh, each of its 17 parts some
const char* const zox_tst_body_lines = "flesh on=hips width=0.4\nflesh on=waist width=0.3\nflesh on=chest width=0.4\nflesh on=neck width=0.15\nflesh on=shoulder width=0.18\nflesh on=upper_arm width=0.16\n"
    "flesh on=forearm width=0.14\nflesh on=hand width=0.12\nflesh on=thigh width=0.22\nflesh on=shin width=0.16\nflesh on=foot width=0.13\nstrand on=chest onto=upper_arm at=0.6,0.5 width=0.12\n";

#define zox_tst_part_count 17
static entity zox_tst_part_models[zox_tst_part_count + 1];      // the whole one last
static entity zox_tst_part_cuts[zox_tst_part_count];

static byte zox_tst_part_ready(ecs* world) {
    static const byte2 parts[zox_tst_part_count] = { { body_chest, 0 }, { body_head, 0 }, { body_hips, 0 }, { body_shoulder, 0 }, { body_shoulder, 1 }, { body_upper_arm, 0 }, { body_upper_arm, 1 },
        { body_forearm, 0 }, { body_forearm, 1 }, { body_hand, 0 }, { body_hand, 1 }, { body_thigh, 0 }, { body_thigh, 1 }, { body_shin, 0 }, { body_shin, 1 }, { body_foot, 0 }, { body_foot, 1 } };
    byte made = 1;
    for (byte i = 0; i <= zox_tst_part_count; i++) {
        if (!zox_tst_part_models[i]) {
            zox_tst_part_models[i] = zox_tst_head(world, "body", zox_tst_body_lines, "soft=0.2 even=1");
            if (i < zox_tst_part_count) {
                zox_setv(zox_tst_part_models[i], ModelPart, parts[i]);
            }
            made = 0;
        } else {
            made &= !zox_has(zox_tst_part_models[i], Generating);
        }
    }
    // and cut from the whole one
    for (byte i = 0; i < zox_tst_part_count; i++) {
        if (!zox_tst_part_cuts[i]) {
            zox_tst_part_cuts[i] = spawn_vox_unmeshed(world, 0, "cut", zox_tst_head_depth - 1);
            model_cut_from(world, zox_tst_part_cuts[i], zox_tst_part_models[zox_tst_part_count], parts[i]);
            made = 0;
        } else {
            made &= !zox_has(zox_tst_part_cuts[i], Generating);
        }
    }
    zox_tst_waiting = "all of them made";
    return made;
}

static void zox_tst_part_read(ecs* world, entity model, byte* voxels, byte* bones, int side) {
    octree_fill_grid(*zox_get(model, VoxelNode), 0, zox_tst_head_depth, int3_zero, int3_zero, voxels, side, 0);
    octree_fill_grid(*zox_get(model, BoneNode), 0, zox_tst_head_depth, int3_zero, int3_zero, bones, side, 0);
}

// how many voxels a limb's part has before its joint, over a voxel's rounding
static int zox_tst_part_before(ecs* world, entity model, const byte* voxels, int side) {
    const ModelLimbs* limbs = zox_get(model, ModelLimbs);
    const byte2 of = zox_getv(model, ModelPart);
    int before = 0;
    for (int i = 0; i < limbs->length; i++) {
        const ModelLimb* limb = &limbs->value[i];
        if (limb->part != of.x || !limb->side || (limb->side > 0) != of.y) {
            continue;
        }
        const float3 way = float3_normalize(float3_sub(limb->to, limb->from));
        for (int j = 0; j < side * side * side; j++) {
            const float3 p = { j / (side * side) + 0.5f, j / side % side + 0.5f, j % side + 0.5f };
            before += voxels[j] && float3_dot(float3_sub(p, limb->from), way) < -0.01f;
        }
    }
    return before;
}

// how many voxels a part cut from the whole has that the one made alone doesn't have there, and the other way
static int zox_tst_part_cut_other(ecs* world, entity cut, const byte* alone, byte* voxels, int side) {
    const int3 low = ushort3_to_int3(zox_get(cut, ModelCut)->low);
    const int3 size = zox_getv(cut, ChunkSize);
    int other = 0;
    octree_fill_grid(*zox_get(cut, VoxelNode), 0, zox_tst_head_depth - 1, int3_zero, int3_zero, voxels, side, 0);
    for (int x = 0; x < side; x++) for (int y = 0; y < side; y++) for (int z = 0; z < side; z++) {
        const int3 at = { x - low.x, y - low.y, z - low.z };
        const byte in = at.x >= 0 && at.y >= 0 && at.z >= 0 && at.x < size.x && at.y < size.y && at.z < size.z;
        other += alone[(x * side + y) * side + z] != (in ? voxels[(at.x * side + at.y) * side + at.z] : 0);
    }
    return other;
}

// how many cells past a tree's end a block read at its corner has something in: a part at the edge of its body's cube is read from there
static int zox_tst_part_past(ecs* world, entity model) {
    enum { half = 4, side = half * 2, all = side * side * side };
    byte voxels[all], bones[all];
    CutBlock block = { voxels, bones };
    memset(voxels, 255, all);
    memset(bones, 255, all);
    cut_fill(zox_get(model, VoxelNode), zox_get(model, BoneNode), zox_tst_head_depth, int3_single(octree_size(zox_tst_head_depth) - half), side, &block);
    int past = 0;
    for (int i = 0; i < all; i++) {
        past += (i / (side * side) >= half || i / side % side >= half || i % side >= half) && (voxels[i] || bones[i]);
    }
    return past;
}

static void zox_tst_part_check(ecs* world) {
    const int side = octree_size(zox_tst_head_depth), all = side * side * side;
    byte* whole = malloc(all);
    byte* whole_bones = malloc(all);
    byte* voxels = malloc(all);
    byte* bones = malloc(all);
    byte* times = calloc(all, 1);
    byte* cut = malloc(all);
    int unlike = 0;
    int filled = 0, left_out = 0, twice = 0, other = 0, empty = 0, before = 0;
    zox_tst_part_read(world, zox_tst_part_models[zox_tst_part_count], whole, whole_bones, side);
    for (byte i = 0; i < zox_tst_part_count; i++) {
        int own = 0;
        zox_tst_part_read(world, zox_tst_part_models[i], voxels, bones, side);
        for (int j = 0; j < all; j++) {
            if (voxels[j]) {
                own++;
                times[j]++;
                other += voxels[j] != whole[j] || bones[j] != whole_bones[j];
            }
        }
        empty += !own;
        unlike += zox_tst_part_cut_other(world, zox_tst_part_cuts[i], voxels, cut, side);
        before += zox_tst_part_before(world, zox_tst_part_models[i], voxels, side);
        zox_log("[tst] part [%i] has [%i] voxels", i, own);
    }
    for (int j = 0; j < all; j++) {
        filled += whole[j] != 0;
        left_out += whole[j] && !times[j];
        twice += times[j] > 1;
    }
    zox_log("[tst] the whole has [%i]", filled);
    zox_tst_check(filled > 1000 && !empty, "the whole has [%i] voxels and [%i] parts none", filled, empty);
    zox_tst_check(!left_out && !twice, "[%i] voxels of [%i] are in no part and [%i] in two", left_out, filled, twice);
    zox_tst_check(!other, "[%i] voxels aren't as in the whole", other);
    zox_tst_check(!unlike, "[%i] voxels of parts cut from the whole are not as made alone", unlike);
    zox_tst_check(!before, "[%i] voxels of limbs are before their joints, so another's part would not fit there", before);
    const int past = zox_tst_part_past(world, zox_tst_part_models[zox_tst_part_count]);
    zox_tst_check(!past, "[%i] cells past the end of its tree have something in them", past);
    free(whole);
    free(whole_bones);
    free(voxels);
    free(bones);
    free(times);
    free(cut);
}
