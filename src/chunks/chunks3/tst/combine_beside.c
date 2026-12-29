// tst: combine_beside, an arm hanging against cloth it isn't under (shorts) keeps all its flesh, whichever's placed first: it
//  was cut away with the cloth it took the place of, the bones in it seen
//  - a chest, hips beside an arm under it, cloth over the hips two thick, the arm a voxel into it
//  - run: bash bsh/tst.sh combine_beside

// how many of the arm's voxels are there, the cloth placed before it or after
static int zox_tst_beside_arm(ecs* world, const entity* parts, byte cloth_first) {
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
    int count = 0;
    for (byte x = 4; x < 7; x++) for (byte y = 0; y < 6; y++) for (byte z = 0; z < 3; z++) {
        const VoxelNode* voxel = get_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, (byte3) { x, y, z });
        count += voxel && voxel->value && !color_rgb_equals(zox_get(e, ColorRGBs)->value[voxel->value - 1], zox_tst_skirt_cloth);
    }
    zox_delete(e);
    return count;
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
    for (byte i = 0; i < 4; i++) {
        zox_delete(parts[i]);
    }
}
