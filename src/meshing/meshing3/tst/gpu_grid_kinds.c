// tst: gpu_grid_kinds, a realm's grid of 16, 17, 256 and 257 kinds (air one of them) packed (fun/grid_pack.c) and meshed on
//  the gpu, a cell then 4, 8, 8 and 16 bits. The list sent has only the kinds met
//  - every other voxel of a chunk is a block, each kind at least once: all six sides of each show, with their own block's uvs and
//    glow. More of them than tiles there are: a tile's 256th comes round again, told apart by its glow
//  - one side beside a finer chunk shows a quarter: its samples are found after cells of each width
//  - run: bash bsh/tst.sh gpu_grid_kinds
#define zox_tst_ggk_depth 3
#define zox_tst_ggk_blocks 300

static void zox_tst_ggk_mesh(GpuMesher* mesher, uint kinds, uint bits) {
    const byte depth = zox_tst_ggk_depth;
    const int size = octree_size(depth), length = size + 2;
    const uint cells = gpu_mesh_grid_bytes(depth);
    ushort grid[cells];
    memset(grid, 0, sizeof(grid));
    uint voxels = 0;
    // its list has every block backwards, more of them than its cells do
    uint list[zox_tst_ggk_blocks + 1];
    for (int i = 0; i <= zox_tst_ggk_blocks; i++) {
        const int n = zox_tst_ggk_blocks - i;
        list[i] = i ? gpu_mesh_block(zox_block_material_solid, n / 255, 0, 1, 1 + n % 255) : 0;
    }
    for (int x = 0; x < size; x++) for (int y = 0; y < size; y++) for (int z = 0; z < size; z++) {
        if ((x + y + z) & 1) {
            grid[voxel_grid_index(length, x, y, z)] = 2 + voxels++ % (kinds - 1);
        }
    }
    // the side at the right of y 0, z 0 (x 7 has a block there): one of its 4 samples shows
    byte samples[size * size * 4];
    memset(samples, 0, sizeof(samples));
    memcpy(samples, (byte[4]) { 1, 1, 1, 2 }, 4);
    voxel_borders borders = { .samples = samples, .length = sizeof(samples) };
    borders.plane[direction_right] = (1 << 4) | 1;
    GridVoxels packed = { 0 };
    voxel_grid_pack(&packed, grid, list, zox_tst_ggk_blocks + 1, cells, &borders);
    const voxel_grid_header* header = (const voxel_grid_header*) packed.value;
    zox_tst_check(header && header->bits == bits && header->kinds == kinds,
        "[%u] kinds are packed in [%u] bits a cell, expected [%u], a list of [%u]", kinds, header ? header->bits : 0, bits,
        header ? header->kinds : 0);
    if (!header) {
        return;
    }
    int unlike = 0;
    for (uint i = 0; i < cells; i++) {
        unlike += voxel_grid_block(packed.value, i) != list[grid[i]];
    }
    gpu_mesh_grid(mesher, packed.value, NULL, depth, (1u << 27) - 1, 0, NULL);
    resize_GridVoxels(&packed, 0);
    const uint faces = gpu_mesher_read_faces(mesher);
    zox_tst_check(faces == voxels * 6, "[%u] kinds show [%u] faces, expected [%u]", kinds, faces, voxels * 6);
    if (faces != voxels * 6) {
        return;
    }
    float4* vertices = malloc(faces * 4 * sizeof(float4));
    float2* uvs = malloc(faces * 4 * sizeof(float2));
    zox_gpu_storage_read(mesher->vertices, 0, faces * 4 * sizeof(float4), vertices);
    zox_gpu_storage_read(mesher->vertex_uvs, 0, faces * 4 * sizeof(float2), uvs);
    int wrong = 0, quarters = 0;
    for (uint f = 0; f < faces; f++) {
        // its voxel, from the middle of its face
        const float4* v = &vertices[f * 4];
        const float3 n = int3_to_float3(get_direction_int3(gpu_mesh_vertex_direction((int) v[0].w)));
        const int3 p = { floorf((v[0].x + v[2].x - n.x) / 2), floorf((v[0].y + v[2].y - n.y) / 2), floorf((v[0].z + v[2].z - n.z) / 2) };
        const uint is = list[grid[voxel_grid_index(length, p.x, p.y, p.z)]];
        wrong += uvs[f * 4].x != is >> 24 || ((int) v[0].w & 255) != ((is >> 8) & 255);
        quarters += fabsf(v[2].x - v[0].x) + fabsf(v[2].y - v[0].y) + fabsf(v[2].z - v[0].z) == 1;
    }
    zox_tst_check(!unlike && !wrong && quarters == 1,
        "of [%u] kinds [%i] cells read another block on the cpu, [%i] faces show one on the gpu, [%i] a quarter of a side, expected [1]",
        kinds, unlike, wrong, quarters);
    free(vertices);
    free(uvs);
}

static void zox_tst_gpu_grid_kinds_check(ecs* world) {
    (void) world;
    GpuMesher mesher;
    if (!gpu_mesher_create(&mesher, octree_size(zox_tst_ggk_depth) * octree_size(zox_tst_ggk_depth) * octree_size(zox_tst_ggk_depth) * 3)) {
        zox_tst_check(0, "the gpu mesher couldn't be made");
        return;
    }
    mesher.edge_faces = 0;
    // every corner of a tile's uvs its number
    float2 uvs[255 * 24];
    for (int i = 0; i < 255 * 24; i++) {
        uvs[i] = (float2) { i / 24 + 1, 0 };
    }
    const uint tiles = zox_gpu_storage_buffer(sizeof(uvs), uvs);
    gpu_mesher_set_blocks(&mesher, tiles, zox_block_material_solid, 1);
    zox_tst_ggk_mesh(&mesher, 16, 4);
    zox_tst_ggk_mesh(&mesher, 17, 8);
    zox_tst_ggk_mesh(&mesher, 256, 8);
    zox_tst_ggk_mesh(&mesher, 257, 16);
    zox_gpu_dispose_buffer(tiles);
    gpu_mesher_dispose(&mesher);
}

void zox_tsts_chunks3_gpu_grid_kinds(void) {
    zox_tst_add("gpu_grid_kinds", zox_tst_gpu_mesh_ready, zox_tst_gpu_grid_kinds_check, 10);
    zox_tst_set_args("gpu_grid_kinds", "--window 128x128");
    zox_tst_set_setup("gpu_grid_kinds", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("gpu_grid_kinds");
    zox_tst_set_manual("gpu_grid_kinds");
}
