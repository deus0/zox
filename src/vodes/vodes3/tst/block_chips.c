// tst: block_chips, a hit block's chips (fun/chips.c): as many as asked, cubes the size of its model's voxels in its
//  colours, off where it's hit; none off a block with no model
//  - run: bash bsh/tst.sh block_chips
static void zox_tst_block_chips_check(ecs* world) {
    const byte depth = 3;
    const entity model = zox_new();
    zox_add(model, VoxelNode);
    zox_setv(model, NodeDepth, depth);
    ColorRGBs colors = { 0 };
    initialize_ColorRGBs(&colors, 2);
    colors.value[0] = (color_rgb) { 200, 10, 30 };
    colors.value[1] = (color_rgb) { 20, 90, 210 };
    zox_set_ptr(model, ColorRGBs, colors);
    const entity meta = zox_new();
    const float3 from = { 3, 40, -7 };
    const int before = zox_count_types(Particle3D);
    spawn_block_chips(world, 0, meta, byte3_zero, from, (float3) { 0, 0, 1 }, 0, 0.5f, 9, 5);
    zox_tst_check(zox_count_types(Particle3D) == before, "a block with no model threw chips");
    zox_link(world, meta, ModelLink, model);
    spawn_block_chips(world, 0, meta, byte3_zero, from, (float3) { 0, 0, 1 }, 0, 0.5f, 9, 5);
    zox_tst_check(zox_count_types(Particle3D) == before + 9, "[%i] chips, not 9", zox_count_types(Particle3D) - before);
    int wrong_place = 0, wrong_colour = 0, wrong_size = 0, backwards = 0;
    zox_each_begin(Particle3D);
        const color c = zox_getv(e, Color);
        const byte first = c.r == 200 && c.g == 10 && c.b == 30, second = c.r == 20 && c.g == 90 && c.b == 210;
        wrong_colour += !first && !second;
        wrong_place += !float3_equals(zox_getv(e, Position3D), from);
        wrong_size += fabsf(zox_getv(e, Scale1) * vox_model_scale - 0.5f / octree_size(depth)) > 0.00001f;
        backwards += zox_getv(e, Velocity3D).z < 0;
    zox_each_end();
    zox_tst_check(!wrong_place && !backwards, "[%i] chips not from the hit, [%i] into the block", wrong_place, backwards);
    zox_tst_check(!wrong_colour && !wrong_size, "[%i] chips not its colours, [%i] not its voxels' size", wrong_colour, wrong_size);
    dispose_ColorRGBs(&colors);
    zox_delete(meta);
    zox_delete(model);
}
