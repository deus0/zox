// tst: body_full, a body exactly as tall as the most there's room for keeps its legs, in a cube no deeper than it needs (sys/combine.c)
//  - its parts' boxes only: a trunk at the bottom, then legs under it that lift it to the top. One voxel more is refused
//  - run: bash bsh/tst.sh body_full
static void zox_tst_body_full_check(ecs* world) {
    const int most = max_model_length, trunk = most * 3 / 4;
    const entity slots[2] = { zox_new(), zox_new() };
    CombineList voxes = { 0 };
    CombinePositions positions = { 0 };
    CombineDepths depths = { 0 };
    CombineHeights heights = { 0 };
    CombineOver overs = { 0 };
    ushort3 size = ushort3_zero;
    byte max_depth = 0;
    body_build b = { &voxes, &positions, &depths, &heights, &overs, create_entity_array_d(1), &size, &max_depth, 1 };
    for (byte i = 0; i < 2; i++) {
        zox_setv(slots[i], PartIndex, 0);
    }
    int3 at = int3_zero, under = { 0, trunk - most, 0 }, past = { 0, -1, 0 };
    zox_tst_check(body_build_add(world, &b, slots[0], slots[0], 0, 0, &at, (int3) { 8, trunk, 8 }), "a trunk [%i] high was refused", trunk);
    zox_tst_check(body_build_add(world, &b, slots[1], slots[1], 0, 0, &under, (int3) { 8, most - trunk, 8 }), "legs that make a body [%i] tall were refused", most);
    zox_tst_check(size.y == most && octree_size(max_depth) == most, "a body [%i] tall is in a cube [%i] wide", size.y, octree_size(max_depth));
    zox_tst_check(!body_build_add(world, &b, slots[1], slots[1], 0, 0, &past, int3_single(1)), "a part past the most a body can be was taken");
    dispose_entity_array_d(b.slots);
    dispose_CombineList(&voxes);
    dispose_CombinePositions(&positions);
    dispose_CombineDepths(&depths);
    dispose_CombineHeights(&heights);
    dispose_CombineOver(&overs);
    zox_delete(slots[0]);
    zox_delete(slots[1]);
}
