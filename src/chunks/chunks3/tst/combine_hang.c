// tst: combine_hang, two pieces hanging side by side from a cloth made round hips and a leg (combine_hang), the leg in a cloth of its own
//  - each of their voxels is its own piece's, and none of them is by the leg or its cloth: that gave way, the leg behind it in its colour
//  - one piece meets the other with no gap: they're joined, a skirt is closed
//  - run: bash bsh/tst.sh combine_hang

static void zox_tst_combine_hang_check(ecs* world) {
    const color_rgb skin = { 200, 100, 50 }, under = { 20, 200, 40 };
    const entity hips = zox_tst_skirt_box(world, (byte3) { 0, 0, 0 }, (byte3) { 3, 1, 1 }, 0, skin), leg = zox_tst_skirt_box(world, (byte3) { 0, 0, 0 }, (byte3) { 3, 4, 0 }, 0, skin);
    const ushort3 places[2] = { { 0, 5, 0 }, { 0, 0, 0 } };
    entity voxes[4] = { hips, leg };
    // the leg's cloth is at 1 behind it, the one that hangs at 2
    for (byte i = 0; i < 2; i++) {
        const byte z = i + 1;
        const entity e = voxes[i + 2] = zox_tst_skirt_box(world, (byte3) { 0, i ? 1 : 0, z }, (byte3) { 3, i ? 6 : 3, z }, z, i ? zox_tst_skirt_cloth : under);
        zox_add(e, BoneNode);
        zox_add(e, CombineList);
        zox_add(e, CombinePositions);
        for (byte k = 0; k < 2; k++) {
            add_to_CombineList(zox_getm(e, CombineList), voxes[k]);
            add_to_CombinePositions(zox_getm(e, CombinePositions), places[k]);
        }
        byte3 p = { 0, 0, z };
        for (p.x = 0; p.x < 4; p.x++) for (p.y = 0; p.y < 7; p.y++) {
            set_BoneNode(zox_getm(e, BoneNode), zox_tst_skirt_depth, p, !i ? 2 : p.y > 4 ? 1 : p.x < 2 ? 3 : 4);
        }
    }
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
    const entity list[6] = { hips, leg, voxes[2], voxes[3], voxes[3], voxes[3] };
    const byte fit = combine_over | combine_fitted | combine_worn, parents[6] = { 0, 1, 2, 1, 1, 1 };
    const byte flags[6] = { 0, 0, fit | combine_fit, fit | combine_fit, fit | combine_hang, fit | combine_hang };
    for (byte i = 0; i < 6; i++) {
        add_to_CombineList(zox_getm(e, CombineList), list[i]);
        add_to_CombinePositions(zox_getm(e, CombinePositions), i < 2 ? places[i] : (ushort3) { 0, 0, 0 });
        add_to_CombineOver(zox_getm(e, CombineOver), flags[i]);
        add_to_CombineParents(zox_getm(e, CombineParents), parents[i]);
    }
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    int pieces[2] = { 0, 0 }, by = 0, dyed = 0;
    byte3 p;
    for (p.x = 0; p.x < 4; p.x++) for (p.y = 1; p.y < 4; p.y++) {
        p.z = 2;
        const byte its = getv_BoneNode(zox_get(e, BoneNode), zox_tst_skirt_depth, p);
        pieces[0] += its == 5 && p.x < 2;
        pieces[1] += its == 6 && p.x > 1;
        p.z = 1;
        by += getv_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, p) != 0;
        p.z = 0;
        const byte value = getv_VoxelNode(zox_get(e, VoxelNode), zox_tst_skirt_depth, p);
        dyed += value && color_rgb_equals(zox_get(e, ColorRGBs)->value[value - 1], under);
    }
    zox_tst_check(pieces[0] == 6 && pieces[1] == 6, "the pieces have [%i] and [%i] voxels of 6", pieces[0], pieces[1]);
    zox_tst_check(!by, "[%i] voxels of the leg's cloth are by what hangs", by);
    zox_tst_check(dyed == 12, "[%i] of 12 of the leg have its cloth's colour", dyed);
    zox_delete(e);
    for (byte i = 0; i < 4; i++) {
        zox_delete(voxes[i]);
    }
}
