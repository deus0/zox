// tst: flesh_keep, a skin that settles wide wears the fat on a round head thin, one that keeps its forms leaves it as big, and a narrow lump on its front still goes, of fat or of muscle
//  - run: bash bsh/tst.sh flesh_keep --module models
#define zox_tst_keep_count 5
static entity zox_tst_keep_models[zox_tst_keep_count];

static byte zox_tst_keep_ready(ecs* world) {
    static const char* const fat = "pad on=head at=0.5 push=0 wide=1.5 long=1.5 thick=0.25 firm=0.9\npad on=head at=0.5 push=0.85 wide=0.3 long=0.3 thick=0.6\n";
    static const char* const muscle = "strand on=head at=0.48,0.52 push=0.4 width=0.14 blend=0\n";
    const char* const lines[zox_tst_keep_count] = { fat, fat, fat, muscle, muscle };
    static const char* const skins[zox_tst_keep_count] = { "soft=0", "soft=0.35 even=1 face=1", "soft=0.35 even=1 face=1 keep=1", "soft=0", "soft=0.35 even=1 face=1 keep=1" };
    static const char* const names[zox_tst_keep_count] = { "keep_plain", "keep_worn", "keep_kept", "keep_muscle", "keep_muscle_kept" };
    byte made = 1;
    for (byte i = 0; i < zox_tst_keep_count; i++) {
        if (!zox_tst_keep_models[i]) {
            zox_tst_keep_models[i] = zox_tst_head(world, names[i], lines[i], skins[i]);
            made = 0;
        } else {
            made &= !zox_has(zox_tst_keep_models[i], Generating);
        }
    }
    zox_tst_waiting = "all five made";
    return made;
}

static int zox_tst_keep_voxels(ecs* world, entity model) {
    const int side = octree_size(zox_tst_head_depth), all = side * side * side;
    byte* voxels = malloc(all);
    octree_fill_grid(*zox_get(model, VoxelNode), 0, zox_tst_head_depth, int3_zero, int3_zero, voxels, side, 0);
    int count = 0;
    for (int i = 0; i < all; i++) {
        count += voxels[i] != 0;
    }
    free(voxels);
    return count;
}

static void zox_tst_keep_check(ecs* world) {
    int lump[zox_tst_keep_count], big[zox_tst_keep_count];
    for (byte i = 0; i < zox_tst_keep_count; i++) {
        // how much further its front goes than its back
        lump[i] = zox_tst_head_end(world, zox_tst_keep_models[i], 0.5f, 1) + zox_tst_head_end(world, zox_tst_keep_models[i], 0.5f, -1) + 1 - octree_size(zox_tst_head_depth);
        big[i] = zox_tst_keep_voxels(world, zox_tst_keep_models[i]);
    }
    zox_log("[tst] lumps [%i %i %i %i %i] voxels [%i %i %i %i %i]", lump[0], lump[1], lump[2], lump[3], lump[4], big[0], big[1], big[2], big[3], big[4]);
    zox_tst_check(big[1] < big[0] * 0.95f, "a wide settle doesn't wear a head thin, [%i] of [%i], there's nothing to keep", big[1], big[0]);
    zox_tst_check(big[0] - big[2] < (big[0] - big[1]) / 2, "a head that keeps its size is [%i] voxels, not [%i], [%i] worn", big[2], big[0], big[1]);
    zox_tst_check(lump[2] < lump[0], "its lump is as high as with no settling, [%i] and [%i]", lump[2], lump[0]);
    zox_tst_check(lump[4] < lump[3], "a lump of muscle is as high as with no settling, [%i] and [%i]", lump[4], lump[3]);
}
