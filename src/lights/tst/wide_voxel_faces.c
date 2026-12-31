// tst: wide_voxel_faces, a chunk of a realm's block 1 beside a chunk of its block 257: each the first kind in its chunk's list,
//  one stone one water, so a voxel read past its own list, or a byte in the cpu's grids, takes the water for stone
//  - its faces (meshing3/sys/build_grid.c): stone shows its side to the water, water none to the stone, only its top where
//    no chunk is
//  - its uvs: each face by its own block's place in the tilemap
//  - its light (fun/smooth_grid.c): the water doesn't stop it, each face's corners as the trees say (smooth_face_lights)
//  - run: bash bsh/tst.sh wide_voxel_faces
#define zox_tst_wvf_wide 257
#define zox_tst_wvf_tiles 2      // only these two have one
#define zox_tst_wvf_depth 2
#define zox_tst_wvf_glow 85

// a chunk's faces by direction, and how many of their corners have another block's uvs
static int zox_tst_wvf_mesh(entity_table* materials, const TilemapUVs* uvs, chunk_voxels chunk, chunk_voxels beside,
    byte direction, byte material, int block, int* faces)
{
    const byte depth = zox_tst_wvf_depth;
    chunk_voxels neighbors[6] = { { NULL } };
    const byte depths[6] = { depth, depth, depth, depth, depth, depth };
    neighbors[direction] = beside;
    ushort* buffer = malloc(voxel_grid_bytes(depth));
    voxel_grid grid;
    voxel_grid_fill(&grid, buffer, chunk, neighbors, depths, depth, materials, material);
    const int size = octree_size(depth);
    for (int x = 0; x < size; x++) for (int y = 0; y < size; y++) for (int z = 0; z < size; z++) {
        const byte shows = voxel_grid_shows(&grid, size, voxel_grid_index(grid.length, x, y, z), x, y, z);
        for (byte d = 0; d < 6; d++) {
            faces[d] += (shows >> d) & 1;
        }
    }
    mesh_uvs_build_data mesh = {
        .indicies = create_int_array_d(initial_dynamic_array_size),
        .vertices = create_float3_array_d(initial_dynamic_array_size),
        .uvs = create_float2_array_d(initial_dynamic_array_size),
        .color_rgbs = create_color_array_d(initial_dynamic_array_size)
    };
    entity_table tiles = { 0 };
    entity_table_of(&tiles, materials->world, block_tile_of);
    build_textured_grid(&grid, (terrain_build_data) { .tilemap_uvs = uvs, .tiles = &tiles, .mesh_data = &mesh }, depth, 1);
    int wrong = 0;
    for (size_t i = 0; i < mesh.uvs->size; i++) {
        wrong += mesh.uvs->data[i].x != block;
    }
    dispose_int_array_d(mesh.indicies);
    dispose_float3_array_d(mesh.vertices);
    dispose_float2_array_d(mesh.uvs);
    dispose_color_array_d(mesh.color_rgbs);
    voxel_grid_free(&grid);
    free(buffer);
    return wrong;
}

// a bare realm of 257 blocks, the last a glowing water half a block high
static entity zox_tst_wvf_realm(ecs* world) {
    const entity realm = zox_tst_blocks_manager(world);
    for (int i = 1; i <= zox_tst_wvf_wide; i++) {
        const entity block = zox_ins(world, prefab_block);
        zox_set_parent(world, block, realm);
        const byte water = i == zox_tst_wvf_wide;
        zox_setv(block, BlockModel, zox_block_solid);
        zox_setv(block, BlockMaterial, water ? zox_block_material_liquid : zox_block_material_solid);
        zox_setv(block, BlockCollider, water ? zox_block_air : zox_block_solid);
        zox_setv(block, BlockLightPass, water);
        if (water) {
            zox_set(block, BlockGlow, { zox_tst_wvf_glow });
            zox_set(block, BlockWaterLevel, { zox_water_level_source / 2 });
        }
        if (water || i == 1) {
            zox_setv(block, TilemapIndex, 1 + water);
        }
        add_to_BlockLinks(zox_getm(realm, BlockLinks), block);
    }
    return realm;
}

// its tilemap's uvs, each corner whose it is
static void zox_tst_wvf_uvs(TilemapUVs* uvs) {
    initialize_TilemapUVs(uvs, zox_tst_wvf_tiles * 24);
    for (int i = 0; i < uvs->length; i++) {
        uvs->value[i] = (float2) { i / 24 + 1, 0 };
    }
}

static void zox_tst_wide_voxel_faces_check(ecs* world) {
    const entity realm = zox_tst_wvf_realm(world);
    TilemapUVs uvs = { 0 };
    zox_tst_wvf_uvs(&uvs);
    VoxelNode place = octree_leaf_init(1);
    const BlockLinks* all = zox_get(realm, BlockLinks);
    entity kinds[2][2] = { { 0, all->value[0] }, { 0, all->value[zox_tst_wvf_wide - 1] } };
    ChunkBlocks lists[2] = { { .value = kinds[0], .length = 2 }, { .value = kinds[1], .length = 2 } };
    const chunk_voxels stone = { &place, &lists[0] }, water = { &place, &lists[1] };
    entity_table materials = { 0 }, solidity = { 0 };
    entity_table_of(&materials, world, block_material_of);
    entity_table_of(&solidity, world, block_solidity_of);
    const int side = octree_size(zox_tst_wvf_depth) * octree_size(zox_tst_wvf_depth);
    int dry[6] = { 0 }, wet[6] = { 0 };
    const int dry_wrong = zox_tst_wvf_mesh(&materials, &uvs, stone, water, direction_right, zox_block_material_solid, 1, dry);
    const int wet_wrong = zox_tst_wvf_mesh(&materials, &uvs, water, stone, direction_left, zox_block_material_liquid,
        2, wet);
    for (byte d = 0; d < 6; d++) {
        const int stone_shows = d == direction_right || d == direction_up ? side : 0, water_shows = d == direction_up ? side : 0;
        zox_tst_check(dry[d] == stone_shows && wet[d] == water_shows, "%s, the stone shows [%i] faces of [%i], the water [%i] of [%i]",
            zox_tst_sides_direction_names[d], dry[d], stone_shows, wet[d], water_shows);
    }
    zox_tst_check(!dry_wrong && !wet_wrong, "corners with another block's uvs: the stone's [%i], the water's [%i]", dry_wrong, wet_wrong);
    // the light beside it, brighter up through the water
    LightOctree sky = octree_leaf_init(sunlight), wet_light = octree_leaf_init(0);
    create_LightOctree(&wet_light);
    for (byte x = 0; x < 4; x++) for (byte y = 0; y < 4; y++) for (byte z = 0; z < 4; z++) {
        set_LightOctree(&wet_light, zox_tst_wvf_depth, (byte3) { x, y, z }, 100 + y * 20 + z * 5);
    }
    const byte middle = OCTREE_INDEX(0, 0, 0), right = OCTREE_INDEX(1, 0, 0);
    chunk_voxels voxels[27] = { { NULL } };
    const LightOctree* lights[27] = { NULL };
    spinlock free_lock;
    spinlock_init(&free_lock);
    spinlock* locks[27] = { NULL };
    voxels[middle] = stone, voxels[right] = water;
    lights[middle] = &sky, lights[right] = &wet_light;
    locks[middle] = locks[right] = &free_lock;
    const int mismatches = zox_tst_smooth_grid_mismatches(lights, locks, voxels, locks, &solidity, zox_tst_wvf_depth);
    zox_tst_check(!mismatches, "[%i] faces lit as if the water were stone", mismatches);
    collapse_LightOctree(&wet_light);
    dispose_TilemapUVs(&uvs);
    zox_delete(realm);
}

// tst: wide_voxel_gpu, the same two chunks meshed on the gpu (meshing3/fun/gpu_mesh.c), its grid's list what each
//  kind is: a block taken for another draws the water as stone
//  - stone shows its side to the water and its top, water its top, half a block high
//  - each face its own block's uvs and glow, its corners lit as the trees say
//  - run: bash bsh/tst.sh wide_voxel_gpu
static void zox_tst_wide_voxel_gpu_check(ecs* world) {
    const byte depth = zox_tst_wvf_depth;
    const int side = octree_size(depth) * octree_size(depth);
    GpuMesher mesher;
    if (!gpu_mesher_create(&mesher, side * 6)) {
        zox_tst_check(0, "the gpu mesher couldn't be made");
        return;
    }
    mesher.edge_faces = 0;
    const entity realm = zox_tst_wvf_realm(world);
    TilemapUVs uvs = { 0 };
    zox_tst_wvf_uvs(&uvs);
    const uint tiles = zox_gpu_storage_buffer(uvs.length * sizeof(float2), uvs.value);
    entity_table solidity = { 0 };
    entity_table_of(&solidity, world, block_solidity_of);
    VoxelNode place = octree_leaf_init(1);
    const BlockLinks* all = zox_get(realm, BlockLinks);
    entity kinds[2][2] = { { 0, all->value[0] }, { 0, all->value[zox_tst_wvf_wide - 1] } };
    ChunkBlocks lists[2] = { { .value = kinds[0], .length = 2 }, { .value = kinds[1], .length = 2 } };
    const chunk_voxels stone = { &place, &lists[0] }, water = { &place, &lists[1] };
    LightOctree sky = octree_leaf_init(sunlight), dim = octree_leaf_init(100);
    spinlock free_lock;
    spinlock_init(&free_lock);
    for (byte wet = 0; wet < 2; wet++) {
        const byte middle = OCTREE_INDEX(0, 0, 0), beside = wet ? OCTREE_INDEX(-1, 0, 0) : OCTREE_INDEX(1, 0, 0);
        chunk_voxels voxels[27] = { { NULL } };
        const LightOctree* lights[27] = { NULL };
        spinlock* locks[27] = { NULL };
        voxels[middle] = wet ? water : stone, voxels[beside] = wet ? stone : water;
        lights[middle] = wet ? &dim : &sky, lights[beside] = wet ? &sky : &dim;
        locks[middle] = locks[beside] = &free_lock;
        smooth_grid grid = { 0 };
        smooth_grid_fill(&grid, lights, locks, voxels, locks, depth);
        gpu_mesher_set_blocks(&mesher, tiles, wet ? zox_block_material_liquid : zox_block_material_solid, 1);
        GridVoxels packed = { 0 };
        gpu_mesh_pack(world, &packed, &grid, gpu_mesh_grid_bytes(depth));
        zox_tst_gpu_mesh_grid(&mesher, &grid, &packed, depth, sunlight);
        resize_GridVoxels(&packed, 0);
        smooth_grid_free(&grid);
        const uint made = gpu_mesher_read_faces(&mesher);
        float4 vertices[side * 6 * 4];
        float2 vertex_uvs[side * 6 * 4];
        if (made) {
            zox_gpu_storage_read(mesher.vertices, 0, made * 4 * sizeof(float4), vertices);
            zox_gpu_storage_read(mesher.vertex_uvs, 0, made * 4 * sizeof(float2), vertex_uvs);
        }
        const float top = wet ? 0.5f : 1;
        int faces[6] = { 0 }, wrong_uvs = 0, wrong_glows = 0, wrong_tops = 0, wrong_lights = 0;
        for (uint f = 0; f < made; f++) {
            const float4* v = &vertices[f * 4];
            const byte d = gpu_mesh_vertex_direction((int) v[0].w);
            faces[d < 6 ? d : 0]++;
            // its voxel, from the middle of its face
            const float3 n = int3_to_float3(get_direction_int3(d));
            const byte3 p = { (v[0].x + v[2].x - n.x) / 2, (v[0].y + v[2].y - n.y * top) / 2, (v[0].z + v[2].z - n.z) / 2 };
            byte expected[4];
            smooth_face_lights(lights, locks, voxels, locks, &solidity, p, depth, d, expected);
            for (byte c = 0; c < 4; c++) {
                const int w = (int) v[c].w;
                wrong_uvs += vertex_uvs[f * 4 + c].x != (wet ? 2 : 1);
                wrong_glows += (w & 255) != (wet ? zox_tst_wvf_glow : 0);
                wrong_lights += gpu_mesh_vertex_light(w) != expected[zox_tst_gpu_side_vertex[gpu_mesh_vertex_side(w)]];
                wrong_tops += d == direction_up && v[c].y != p.y + top;
            }
        }
        const char* name = wet ? "water" : "stone";
        for (byte d = 0; d < 6; d++) {
            const int shows = d == direction_up || (!wet && d == direction_right) ? side : 0;
            zox_tst_check(faces[d] == shows, "%s, the %s shows [%i] faces of [%i]", zox_tst_sides_direction_names[d], name, faces[d], shows);
        }
        zox_tst_check(!wrong_uvs && !wrong_glows && !wrong_tops && !wrong_lights,
            "the %s's corners with another block's uvs [%i], glow [%i], height [%i], light [%i]", name, wrong_uvs, wrong_glows,
            wrong_tops, wrong_lights);
    }
    zox_gpu_dispose_buffer(tiles);
    gpu_mesher_dispose(&mesher);
    dispose_TilemapUVs(&uvs);
    zox_delete(realm);
}
