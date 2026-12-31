// tst: combine_beside, an arm hanging against cloth it isn't under (shorts) keeps all its flesh, whichever's placed first: it
//  was cut away with the cloth it took the place of, the bones in it seen
//  - and an arm hanging into wide hips and the hips give way to each other about halfway, neither loses its middle, placed first or
//    last: the last one lost all that touched the other, a thin arm nearly all of it
//    nor shows the bone in it
//  - cloth cut off past the arm goes: nothing holds it, it swung there by itself
//  - a chest, hips beside an arm under it, cloth over the hips two thick, the arm a voxel into it
//  - run: bash bsh/tst.sh combine_beside

// a chest, hips and an arm, a cloth over the hips, placed before the arm or after
static entity zox_tst_beside_body(ecs* world, const entity* parts, byte cloth_first) {
    const entity e = zox_new();
    zox_add(e, Chunk3);
    zox_setv(e, NodeDepth, zox_tst_skirt_depth);
    zox_setv(e, RenderDepth, 0);
    zox_setv(e, ChunkSize, int3_zero);
    zox_add(e, VoxelNode);
    zox_add(e, BoneNode);
    zox_add(e, ColorRGBs);
    zox_add(e, CombineList);
    zox_add(e, CombinePositions);
    zox_add(e, CombineParents);
    zox_add(e, CombineOver);
    CombineList* voxes = zox_getm(e, CombineList);
    CombinePositions* positions = zox_getm(e, CombinePositions);
    CombineParents* joined = zox_getm(e, CombineParents);
    CombineOver* over = zox_getm(e, CombineOver);
    resize_CombineList(voxes, 4);
    resize_CombinePositions(positions, 4);
    resize_CombineParents(joined, 4);
    resize_CombineOver(over, 4);
    const byte cloth = cloth_first ? 2 : 3;
    for (byte i = 0; i < 4; i++) {
        voxes->value[i] = parts[i < 2 ? i : i == cloth ? 2 : 3];
        positions->value[i] = byte3_zero;
        joined->value[i] = !i ? 0 : i == cloth ? 2 : 1;
        over->value[i] = i == cloth ? combine_over | combine_fitted : 0;
    }
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    return e;
}

// how many of the arm's voxels are there, the cloth placed before it or after
static int zox_tst_beside_arm(ecs* world, const entity* parts, byte cloth_first) {
    const entity e = zox_tst_beside_body(world, parts, cloth_first);
    int count = 0;
    for (byte x = 4; x < 7; x++) for (byte y = 0; y < 6; y++) for (byte z = 0; z < 3; z++) {
        const VoxelNode* voxel = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, (byte3) { x, y, z });
        count += voxel && voxel->value && !color_rgb_equals(zox_get(e, ColorRGBs)->value[voxel->value - 1], zox_tst_skirt_cloth);
    }
    zox_delete(e);
    return count;
}

// how many of the cloth's voxels are at an x
static int zox_tst_beside_cloth(ecs* world, entity e, byte x) {
    int count = 0;
    for (byte y = 0; y < 8; y++) for (byte z = 0; z < 3; z++) {
        const VoxelNode* voxel = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, (byte3) { x, y, z });
        count += voxel && voxel->value && color_rgb_equals(zox_get(e, ColorRGBs)->value[voxel->value - 1], zox_tst_skirt_cloth);
    }
    return count;
}

// each voxel along x of a hips and an arm that share a voxel, by their colours: h, a, bone b or . and how many of the bone in them show
static int zox_tst_beside_shared(ecs* world, byte arm_first, char* row) {
    const color_rgb hips = { 200, 100, 50 }, arm = { 100, 200, 50 }, bone = { 220, 220, 180 };
    const entity parts[] = {
        zox_tst_skirt_box(world, (byte3) { 0, 6, 0 }, (byte3) { 7, 7, 2 }, 0, hips),      // chest
        zox_tst_skirt_box(world, (byte3) { 0, 0, 0 }, (byte3) { arm_first ? 2 : 4, 4, 2 }, 0, arm_first ? arm : hips),
        zox_tst_skirt_box(world, (byte3) { 0, 0, 0 }, (byte3) { arm_first ? 4 : 2, 4, 2 }, 0, arm_first ? hips : arm) };
    const entity e = zox_new();
    zox_add(e, Chunk3);
    zox_setv(e, NodeDepth, zox_tst_skirt_depth);
    zox_setv(e, RenderDepth, 0);
    zox_setv(e, ChunkSize, int3_zero);
    zox_add(e, VoxelNode);
    zox_add(e, BoneNode);
    zox_add(e, ColorRGBs);
    zox_add(e, CombineList);
    zox_add(e, CombinePositions);
    zox_add(e, CombineParents);
    resize_CombineList(zox_getm(e, CombineList), 3);
    resize_CombinePositions(zox_getm(e, CombinePositions), 3);
    resize_CombineParents(zox_getm(e, CombineParents), 3);
    for (byte i = 0; i < 3; i++) {
        zox_setv(parts[i], ChunkSize, ((int3) { i == 0 ? 8 : (i == 1) == arm_first ? 3 : 5, 8, 3 }));
        add_to_ColorRGBs(zox_getm(parts[i], ColorRGBs), bone);
        for (byte x = 1; i && x < ((i == 1) == arm_first ? 2 : 4); x++) for (byte y = 1; y < 4; y++) {
            set_chunk_voxel(chunk_voxels_of(world, parts[i]), zox_tst_skirt_depth, (byte3) { x, y, 1 }, 2, 0);
        }
        zox_getm(e, CombineList)->value[i] = parts[i];
        zox_getm(e, CombinePositions)->value[i] = i && (i == 1) == arm_first ? (byte3) { 4, 0, 0 } : byte3_zero;
        zox_getm(e, CombineParents)->value[i] = i ? 1 : 0;
    }
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    for (byte x = 0; x < 8; x++) {
        const VoxelNode* voxel = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, (byte3) { x, 1, 1 });
        const color_rgb colour = !voxel || !voxel->value ? hips : zox_get(e, ColorRGBs)->value[voxel->value - 1];
        row[x] = !voxel || !voxel->value ? '.' : color_rgb_equals(colour, bone) ? 'b' : color_rgb_equals(colour, arm) ? 'a' : 'h';
    }
    row[8] = 0;
    int bare = 0;
    for (byte x = 0; x < 8; x++) for (byte y = 0; y < 5; y++) for (byte z = 0; z < 3; z++) {
        const VoxelNode* voxel = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, (byte3) { x, y, z });
        if (!voxel || !voxel->value || !color_rgb_equals(zox_get(e, ColorRGBs)->value[voxel->value - 1], bone)) {
            continue;
        }
        for (byte d = 0; d < 6; d++) {
            const int3 q = int3_add((int3) { x, y, z }, get_direction_int3(d));
            const VoxelNode* beside = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, int3_to_byte3(q));
            if (!beside || !beside->value) {
                bare++;
                break;
            }
        }
    }
    for (byte i = 0; i < 3; i++) {
        zox_delete(parts[i]);
    }
    zox_delete(e);
    return bare;
}

static void zox_tst_combine_beside_check(ecs* world) {
    const color_rgb skin = { 200, 100, 50 };
    const entity parts[] = {
        zox_tst_skirt_box(world, (byte3) { 0, 6, 0 }, (byte3) { 6, 7, 2 }, 0, skin),     // chest
        zox_tst_skirt_box(world, (byte3) { 0, 0, 0 }, (byte3) { 2, 5, 2 }, 0, skin),     // hips
        zox_tst_skirt_box(world, (byte3) { 3, 0, 0 }, (byte3) { 4, 4, 2 }, 0, zox_tst_skirt_cloth),
        zox_tst_skirt_box(world, (byte3) { 4, 0, 0 }, (byte3) { 6, 5, 2 }, 0, skin) };   // arm
    for (byte first = 0; first < 2; first++) {
        const int arm = zox_tst_beside_arm(world, parts, first);
        zox_tst_check(arm == 54, "[%i] of the arm's 54 voxels are there, the cloth placed %s it", arm, first ? "before" : "after");
    }
    for (byte first = 0; first < 2; first++) {
        char row[9];
        const int bare = zox_tst_beside_shared(world, first, row);
        zox_tst_check(row[0] == 'h' && row[1] != '.' && row[2] != '.' && row[5] != '.' && row[6] == 'a' && strchr(row, '.') < row + 5,
            "hips of 5 and an arm of 3 that share a voxel, the arm placed %s: [%s]", first ? "first" : "last", row);
        zox_tst_check(!bare, "[%i] voxels of bone show where they gave way, the arm placed %s", bare, first ? "first" : "last");
    }
    // the same body in a cloth out past the arm: what's left there once it gave way to the arm is held by nothing
    const entity wide = zox_tst_skirt_box(world, (byte3) { 0, 0, 0 }, (byte3) { 7, 5, 2 }, 0, zox_tst_skirt_cloth);
    const entity low = zox_tst_skirt_box(world, (byte3) { 0, 0, 0 }, (byte3) { 2, 3, 2 }, 0, skin);
    const entity thin = zox_tst_skirt_box(world, (byte3) { 4, 0, 0 }, (byte3) { 5, 5, 2 }, 0, skin);
    const entity body = zox_tst_beside_body(world, (entity[]) { parts[0], low, wide, thin }, 1);
    const int kept = zox_tst_beside_cloth(world, body, 1), loose = zox_tst_beside_cloth(world, body, 7);
    zox_tst_check(kept && !loose, "[%i] cloth voxels on the hips and [%i] loose past the arm", kept, loose);
    zox_delete(body);
    zox_delete(wide);
    zox_delete(low);
    zox_delete(thin);
    for (byte i = 0; i < 4; i++) {
        zox_delete(parts[i]);
    }
}
