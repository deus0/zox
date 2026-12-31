// tst: perf_lights, what a chunk's light and voxel grid costs (lights3/fun/smooth_grid.c), the heaviest part of a game's
//  frame on the cpu (chunk_gpu_grid_system, perf_stream_game's modules)
//  - 27 chunks of hills (zox_tst_gpu_neighbour_chunks) under a sunny sky, dimmer in the 2 voxels over the ground; the middle one's grid filled at each depth it draws at
//  - the same with a blocks' light in every chunk, which fills a second grid
//  - run: bash bsh/tst.sh perf_lights --release
#define zox_tst_pl_depth smooth_grid_depth_max
#define zox_tst_pl_runs 20

static void zox_tst_pl_time(const char* what, const chunk_voxels* voxels, const LightOctree** lights,
    const LightOctree** glows, spinlock** voxels_locks, spinlock** lights_locks, byte depth)
{
    const int grids = 8;
    zox_tst_bench bench = { 0 };
    for (int run = 0; run < zox_tst_pl_runs; run++) {
        int filled = 0;
        const double begin = get_time_ms();
        for (int i = 0; i < grids; i++) {
            smooth_grid grid = { .block_lights = glows, .block_apart = 1 };
            filled += smooth_grid_fill(&grid, lights, lights_locks, voxels, voxels_locks, depth) && !glows == !grid.block;
            free(grid.lights);
            free(grid.block);
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, grids);
        zox_tst_check(filled == grids, "[%s] depth [%i] filled [%i] of [%i] grids", what, depth, filled, grids);
    }
    char name[64];
    snprintf(name, sizeof(name), "%s_depth_%i", what, depth);
    zox_tst_bench_log(&bench, name, "chunk");
}

// as a game's: the sky's one closed node (each voxel its own light was 50 times a game's chunk)
static void zox_tst_pl_light(LightOctree* lights, const VoxelNode* voxels) {
    const byte depth = zox_tst_pl_depth;
    const int length = octree_size(depth);
    octree_create(lights, sizeof(LightOctree), sunlight);
    for (int x = 0; x < length; x++) {
        for (int z = 0; z < length; z++) {
            for (int y = 0, over = 2; y < length; y++) {
                const byte solid = getv_VoxelNode(voxels, depth, (byte3) { x, y, z }) != 0;
                over = solid ? 0 : over + 1;
                if (over <= 2) {
                    set_LightOctree(lights, depth, (byte3) { x, y, z }, solid ? darklight : (byte) (sunlight / 2 + over * 8));
                }
            }
        }
    }
}

static void zox_tst_pl_check(ecs* world) {
    (void) world;
    VoxelNode voxels[27];
    LightOctree lights[27], glows[27];
    zox_tst_gpu_neighbour_chunks(voxels, lights, zox_tst_pl_depth);
    const int middle = octree_size(zox_tst_pl_depth) / 2;
    chunk_voxels voxels27[27];
    const LightOctree* lights27[27];
    const LightOctree* glows27[27];
    spinlock locks[54];
    spinlock* voxels_locks[27];
    spinlock* lights_locks[27];
    zox_tst_gpu_locks27(locks, voxels_locks, lights_locks);
    for (int i = 0; i < 27; i++) {
        close_LightOctree(&lights[i]);
        zox_tst_pl_light(&lights[i], &voxels[i]);
        octree_create(&glows[i], sizeof(LightOctree), darklight);
        set_LightOctree(&glows[i], zox_tst_pl_depth, byte3_single(middle), 200);
        voxels27[i] = (chunk_voxels) { &voxels[i] };
        lights27[i] = &lights[i];
        glows27[i] = &glows[i];
    }
    for (byte depth = zox_tst_pl_depth; depth >= 3; depth--) {
        zox_tst_pl_time("grid", voxels27, lights27, NULL, voxels_locks, lights_locks, depth);
        zox_tst_pl_time("grid_glow", voxels27, lights27, glows27, voxels_locks, lights_locks, depth);
    }
    for (int i = 0; i < 27; i++) {
        close_VoxelNode(&voxels[i]);
        close_LightOctree(&lights[i]);
        close_LightOctree(&glows[i]);
    }
}
