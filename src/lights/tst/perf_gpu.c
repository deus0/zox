// tst: perf_gpu_mesh, what a chunk's mesh costs made on the gpu (meshing3/fun/gpu_mesh.c), at each depth it draws at
//  - the middle of 27 chunks of hills (zox_tst_gpu_neighbour_chunks), its blocks, uvs and smooth light as a game's
//  - pack: its grid made as small as its kinds allow, on the cpu. sent: it uploaded and its work asked for, on the cpu.
//    done: that and waited for, the gpu's part in it
//  - several meshes a frame, a mesh its share: of the frames their least, median and slowest. The least is the shader's,
//    the rest the machine's too
//  - run: bash bsh/tst.sh perf_gpu_mesh --release, on the real gpu with --gpu --vulkan, ZOX_VK_STAGING=1 with it as a card
//    of its own memory
#define zox_tst_pgm_frames 200
#define zox_tst_pgm_wakes 20        // the first not counted: the shader's made, the gpu wakes
#define zox_tst_pgm_meshes 8        // a frame's: the wait alone is about 150us
static byte zox_tst_pgm_depth = 0;  // the next frame's, 2 once all are done
static int zox_tst_pgm_frame = 0;
static double zox_tst_pgm_sent[zox_tst_pgm_frames], zox_tst_pgm_done[zox_tst_pgm_frames];
static GpuMesher zox_tst_pgm_mesher;
static uint zox_tst_pgm_uvs = 0;
static smooth_grid zox_tst_pgm_grids[smooth_grid_depth_max + 1];
static GridVoxels zox_tst_pgm_packed[smooth_grid_depth_max + 1];

static void zox_tst_pgm_set(const float2* uvs) {
    zox_tst_pgm_uvs = zox_gpu_storage_buffer(2 * 24 * sizeof(float2), uvs);
    gpu_mesher_set_blocks(&zox_tst_pgm_mesher, zox_tst_pgm_uvs, zox_block_material_solid, 1);
}

static void zox_tst_pgm_mesh(byte depth) {
    const GpuMeshLighting lighting = { darklight, sunlight };
    gpu_mesh_grid(&zox_tst_pgm_mesher, zox_tst_pgm_packed[depth].value, zox_tst_pgm_grids[depth].lights, depth, (1u << 27) - 1,
        (1u << 27) - 1, &lighting);
}

static int zox_tst_pgm_order(const void* a, const void* b) {
    const double x = *(const double*) a, y = *(const double*) b;
    return (x > y) - (x < y);
}

static void zox_tst_pgm_log(double* us, const char* what, byte depth) {
    qsort(us, zox_tst_pgm_frames, sizeof(double), zox_tst_pgm_order);
    char name[64], unit[64];
    snprintf(name, sizeof(name), "gpu_mesh_%s_depth_%i", what, depth);
    snprintf(unit, sizeof(unit), "us least, median [%.1f], slowest [%.1f]", us[zox_tst_pgm_frames / 2], us[zox_tst_pgm_frames - 1]);
    zox_tst_perf(name, us[0], unit);
}

// packing a chunk's grid at full detail (voxel_grid_pack, on a worker in a game): the hills, a tenth of its cells other kinds
static void zox_tst_pgm_pack(int kinds) {
    const uint cells = gpu_mesh_grid_bytes(terrain_depth);
    ushort grid[cells];
    memcpy(grid, zox_tst_pgm_grids[terrain_depth].voxels, sizeof(grid));
    for (uint i = 0, n = 0; i < cells && kinds; i += 10) {
        grid[i] = 3 + n++ % kinds;
    }
    uint list[3 + kinds];
    for (int i = 0; i < 3 + kinds; i++) {
        list[i] = i ? gpu_mesh_block(zox_block_material_solid, 0, 0, 1, 1) : 0;
    }
    double us[zox_tst_pgm_frames];
    GridVoxels packed = { 0 };
    for (int i = 0; i < zox_tst_pgm_frames; i++) {
        const double start = get_time_ms();
        voxel_grid_pack(&packed, grid, list, 3 + kinds, cells, &(voxel_borders) { 0 });
        us[i] = (get_time_ms() - start) * 1000;
        resize_GridVoxels(&packed, 0);
    }
    qsort(us, zox_tst_pgm_frames, sizeof(double), zox_tst_pgm_order);
    char name[64], unit[64];
    snprintf(name, sizeof(name), "gpu_mesh_pack_more_kinds_%i", kinds);
    snprintf(unit, sizeof(unit), "us least, median [%.1f], slowest [%.1f]", us[zox_tst_pgm_frames / 2], us[zox_tst_pgm_frames - 1]);
    zox_tst_perf(name, us[0], unit);
}

static byte zox_tst_pgm_make(void) {
    const byte most = smooth_grid_depth_max;
    const int length = octree_size(most);
    if (!gpu_mesher_create(&zox_tst_pgm_mesher, length * length * length * 3)) {
        zox_tst_check(0, "the gpu mesher couldn't be made");
        return 0;
    }
    zox_tst_pgm_mesher.edge_faces = 0;
    float2 uvs[2 * 24];
    for (int i = 0; i < 2 * 24; i++) {
        uvs[i] = (float2) { i, 0.5f };
    }
    zox_tst_pgm_set(uvs);
    VoxelNode voxels[27];
    LightOctree lights[27];
    zox_tst_gpu_neighbour_chunks(voxels, lights, most);
    chunk_voxels voxels27[27];
    const LightOctree* lights27[27];
    for (int i = 0; i < 27; i++) {
        reduce_VoxelNode(&voxels[i]);
        reduce_LightOctree(&lights[i]);
        voxels27[i] = (chunk_voxels) { &voxels[i] };
        lights27[i] = &lights[i];
    }
    for (byte depth = most; depth >= 3; depth--) {
        zox_tst_gpu_grid27(&zox_tst_pgm_grids[depth], voxels27, lights27, depth);
        const uint stones[3] = { 0, gpu_mesh_block(zox_block_material_solid, 0, 0, 1, 1), gpu_mesh_block(zox_block_material_solid, 0, 0, 1, 2) };
        voxel_grid_pack(&zox_tst_pgm_packed[depth], zox_tst_pgm_grids[depth].voxels, stones, zox_tst_pgm_grids[depth].kinds.length, gpu_mesh_grid_bytes(depth),
            &(voxel_borders) { 0 });
    }
    for (int i = 0; i < 27; i++) {
        collapse_VoxelNode(&voxels[i]);
        collapse_LightOctree(&lights[i]);
    }
    for (int kinds = 0; kinds <= 256; kinds = kinds ? kinds * 4 : 4) {
        zox_tst_pgm_pack(kinds);
    }
    zox_tst_pgm_depth = most;
    return 1;
}

static byte zox_tst_pgm_ready(ecs* world) {
    if (!zox_tst_gpu_mesh_lights_ready(world)) {
        return 0;
    }
    if (!zox_tst_pgm_mesher.program && !zox_tst_pgm_make()) {
        return 1;
    }
    const byte depth = zox_tst_pgm_depth;
    const double start = get_time_ms();
    for (byte i = 0; i < zox_tst_pgm_meshes; i++) {
        zox_tst_pgm_mesh(depth);
    }
    const double asked = get_time_ms();
    zox_tst_check(gpu_mesher_read_faces(&zox_tst_pgm_mesher), "depth [%i] made no faces", depth);   // it waits for the gpu
    const int frame = zox_tst_pgm_frame++ - zox_tst_pgm_wakes;
    if (frame >= 0) {
        zox_tst_pgm_sent[frame] = (asked - start) * 1000 / zox_tst_pgm_meshes;
        zox_tst_pgm_done[frame] = (get_time_ms() - start) * 1000 / zox_tst_pgm_meshes;
    }
    if (frame + 1 == zox_tst_pgm_frames) {
        zox_tst_pgm_log(zox_tst_pgm_sent, "sent", depth);
        zox_tst_pgm_log(zox_tst_pgm_done, "done", depth);
        zox_tst_pgm_frame = 0;
        zox_tst_pgm_depth--;
    }
    zox_tst_progress((smooth_grid_depth_max - depth) * 1000 + zox_tst_pgm_frame);
    return zox_tst_pgm_depth < 3;
}

static void zox_tst_pgm_check(ecs* world) {
    (void) world;
    for (byte depth = 3; depth <= smooth_grid_depth_max; depth++) {
        smooth_grid_free(&zox_tst_pgm_grids[depth]);
        resize_GridVoxels(&zox_tst_pgm_packed[depth], 0);
    }
    zox_gpu_dispose_buffer(zox_tst_pgm_uvs);
    gpu_mesher_dispose(&zox_tst_pgm_mesher);
}
