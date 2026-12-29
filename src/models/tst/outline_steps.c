// tst: outline_steps, a block model's edges by the Outlines setting (vox_outlines) on a small octree of one colour
//  - 0 leaves it, 1 has its edges in one darker colour, 2 in the black its caller added, what's inside never changes
static void zox_tst_outline_steps_check(ecs* world) {
    (void) world;
    VoxelNode root;
    create_VoxelNode(&root);
    const byte3 size = byte3_single(octree_size(2));
    byte3 pos;
    for (pos.x = 0; pos.x < size.x; pos.x++) {
        for (pos.y = 0; pos.y < size.y; pos.y++) {
            for (pos.z = 0; pos.z < size.z; pos.z++) {
                set_VoxelNode(&root, 2, pos, 1);
            }
        }
    }
    ColorRGBs colors = { 0 };
    spinlock_init(&colors.lock);
    initialize_ColorRGBs(&colors, 1);
    colors.value[0] = (color_rgb) { 180, 60, 40 };

    // step 0: nothing changes, no colour is added
    vox_outlines(&root, 2, &colors, 0);
    zox_tst_check(colors.length == 1, "step 0 changed the palette [%i]", colors.length);
    byte all_one = 1;
    for (pos.x = 0; pos.x < size.x && all_one; pos.x++) {
        for (pos.y = 0; pos.y < size.y && all_one; pos.y++) {
            for (pos.z = 0; pos.z < size.z && all_one; pos.z++) {
                if (getv_VoxelNode(&root, 2, pos) != 1) {
                    all_one = 0;
                }
            }
        }
    }
    zox_tst_check(all_one, "step 0 changed a voxel");

    // step 1: edge voxels take their darker colour, added once to the palette
    vox_outlines(&root, 2, &colors, 1);
    zox_tst_check(colors.length == 2, "step 1 did not add the darker colour [%i]", colors.length);
    const float3 fill_lch = color_rgb_to_oklch(colors.value[0]);
    const float3 dark_lch = color_rgb_to_oklch(colors.value[1]);
    zox_tst_check(dark_lch.x < fill_lch.x, "the darker colour is not darker [%f < %f]", dark_lch.x, fill_lch.x);
    const color_rgb black = { 0, 0, 0 };
    const color_rgb dark = colors.value[1];
    zox_tst_check(!(dark.r == black.r && dark.g == black.g && dark.b == black.b), "the darker colour is black");
    int edges = 0, darkened = 0, interior_lost = 0;
    for (pos.x = 0; pos.x < size.x; pos.x++) {
        for (pos.y = 0; pos.y < size.y; pos.y++) {
            for (pos.z = 0; pos.z < size.z; pos.z++) {
                const byte value = getv_VoxelNode(&root, 2, pos);
                if (byte3_on_edges(pos, size)) {
                    edges++;
                    if (value == 2) {
                        darkened++;
                    }
                } else if (value != 1) {
                    interior_lost++;
                }
            }
        }
    }
    zox_tst_check(edges > 0, "the octree has no edge voxels");
    zox_tst_check(darkened == edges, "step 1 left edge voxels alone [%i of %i]", darkened, edges);
    zox_tst_check(interior_lost == 0, "step 1 changed interior voxels [%i]", interior_lost);

    // step 2: edge voxels take the one black the caller added
    add_to_ColorRGBs(&colors, color_rgb_black);
    zox_tst_check(colors.length == 3, "the black was not added [%i]", colors.length);
    vox_outlines(&root, 2, &colors, 2);
    int blacked = 0;
    interior_lost = 0;
    for (pos.x = 0; pos.x < size.x; pos.x++) {
        for (pos.y = 0; pos.y < size.y; pos.y++) {
            for (pos.z = 0; pos.z < size.z; pos.z++) {
                const byte value = getv_VoxelNode(&root, 2, pos);
                if (byte3_on_edges(pos, size)) {
                    if (value == 3) {
                        blacked++;
                    }
                } else if (value != 1) {
                    interior_lost++;
                }
            }
        }
    }
    zox_tst_check(blacked == edges, "step 2 left edge voxels alone [%i of %i]", blacked, edges);
    zox_tst_check(interior_lost == 0, "step 2 changed interior voxels [%i]", interior_lost);

    dispose_ColorRGBs(&colors);
    collapse_VoxelNode(&root);
}
