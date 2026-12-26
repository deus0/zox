// tst: model_slices, a cube of 4 with one voxel of air inside, cut on each axis (dbg/slices.c): the air shows in the
//  slice, column and row it's at, seen from the axis' high end, every other voxel in its colour
//  - run: bash bsh/tst.sh model_slices
static byte zox_tst_model_slices_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_model_slices_check(ecs* world) {
    (void) world;
    const byte depth = 2;
    VoxelNode voxels;
    create_VoxelNode(&voxels);
    for (int i = 0; i < 64; i++) {
        const byte3 p = { i % 4, i / 4 % 4, i / 16 };
        set_VoxelNode(&voxels, depth, p, p.x != 1 || p.y != 2 || p.z != 0);     // air at 1, 2, 0
    }
    color_rgb red = { 200, 40, 30 };
    const ColorRGBs colors = { .length = 1, .value = &red };
    const int3 air[] = { { 1, 3, 1 }, { 2, 1, 0 }, { 0, 1, 1 } };     // an axis' slice, column, row
    for (byte axis = 0; axis < 3; axis++) {
        int2 size;
        byte* rgb = model_slices_draw(&voxels, &colors, depth, axis, &size);
        int wrong = 0;
        for (int i = 0; rgb && i < 64; i++) {
            const int3 seen = { i / 16, i % 4, i / 4 % 4 };
            const int2 at = model_slices_at(seen.x);
            const int pixels = model_slices_cell / 4;
            const byte* pixel = &rgb[((size_t) (at.y + seen.z * pixels) * size.x + at.x + seen.y * pixels) * 3];
            wrong += !memcmp(pixel, &red, 3) == int3_equals(seen, air[axis]);
        }
        zox_tst_check(rgb && !wrong, "[%i] voxels of 64 drawn wrong along axis [%i]", wrong, axis);
        free(rgb);
    }
    collapse_VoxelNode(&voxels);
}
