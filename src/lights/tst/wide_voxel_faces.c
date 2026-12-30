// tst: wide_voxel_faces, a chunk of block 1 beside a chunk of block 257 on a bare realm: alike in their low byte, one stone
//  one water, so a byte anywhere in the cpu's grids takes the water for stone
//  - its faces (meshing3/sys/build_grid.c): stone shows its side to the water, water none to the stone, only its top where
//    no chunk is
//  - its uvs: each face by its own block's place in the tilemap
//  - its light (fun/smooth_grid.c): the water doesn't stop it, each face's corners as the trees say (smooth_face_lights)
//  - run: bash bsh/tst.sh wide_voxel_faces
#define zox_tst_wvf_wide 257
#define zox_tst_wvf_depth 2

// a chunk's faces by direction, and how many of their corners have another block's uvs
static int zox_tst_wvf_mesh(link_table* materials, const TilemapUVs* uvs, const VoxelNode* chunk, const VoxelNode* beside,
    byte direction, byte material, int block, int* faces)
{
    const byte depth = zox_tst_wvf_depth;
    const VoxelNode* neighbors[6] = { NULL };
    const byte depths[6] = { depth, depth, depth, depth, depth, depth };
    neighbors[direction] = beside;
    ushort* buffer = malloc(voxel_grid_bytes(depth, materials->length));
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
    build_textured_grid(&grid, (terrain_build_data) { .tilemap_uvs = uvs, .mesh_data = &mesh }, depth, 1);
    int wrong = 0;
    for (size_t i = 0; i < mesh.uvs->size; i++) {
        wrong += mesh.uvs->data[i].x != block;
    }
    dispose_int_array_d(mesh.indicies);
    dispose_float3_array_d(mesh.vertices);
    dispose_float2_array_d(mesh.uvs);
    dispose_color_array_d(mesh.color_rgbs);
    free(grid.borders.samples);
    free(buffer);
    return wrong;
}

static void zox_tst_wide_voxel_faces_check(ecs* world) {
    const entity realm = zox_tst_blocks_manager(world);
    for (int i = 1; i <= zox_tst_wvf_wide; i++) {
        const entity block = zox_ins(world, prefab_block);
        zox_set_parent(world, block, realm);
        const byte water = i == zox_tst_wvf_wide;
        zox_setv(block, BlockModel, zox_block_solid);
        zox_setv(block, BlockMaterial, water ? zox_block_material_liquid : zox_block_material_solid);
        zox_setv(block, BlockCollider, water ? zox_block_air : zox_block_solid);
        zox_setv(block, BlockLightPass, water);
        add_to_BlockLinks(zox_getm(realm, BlockLinks), block);
    }
    TilemapUVs uvs = { 0 };
    initialize_TilemapUVs(&uvs, zox_tst_wvf_wide * 24);
    for (int i = 0; i < uvs.length; i++) {
        uvs.value[i] = (float2) { i / 24 + 1, 0 };     // whose they are
    }
    VoxelNode stone = { .value = 1 }, water = { .value = zox_tst_wvf_wide };
    link_table materials = { 0 }, solidity = { 0 };
    block_table(materials, realm, block_material_of);
    block_table(solidity, realm, block_solidity_of);
    const int side = octree_size(zox_tst_wvf_depth) * octree_size(zox_tst_wvf_depth);
    int dry[6] = { 0 }, wet[6] = { 0 };
    const int dry_wrong = zox_tst_wvf_mesh(&materials, &uvs, &stone, &water, direction_right, zox_block_material_solid, 1, dry);
    const int wet_wrong = zox_tst_wvf_mesh(&materials, &uvs, &water, &stone, direction_left, zox_block_material_liquid,
        zox_tst_wvf_wide, wet);
    for (byte d = 0; d < 6; d++) {
        const int stone_shows = d == direction_right || d == direction_up ? side : 0, water_shows = d == direction_up ? side : 0;
        zox_tst_check(dry[d] == stone_shows && wet[d] == water_shows, "%s, the stone shows [%i] faces of [%i], the water [%i] of [%i]",
            zox_tst_sides_direction_names[d], dry[d], stone_shows, wet[d], water_shows);
    }
    zox_tst_check(!dry_wrong && !wet_wrong, "corners with another block's uvs: the stone's [%i], the water's [%i]", dry_wrong, wet_wrong);
    // the light beside it, brighter up through the water
    LightOctree sky = { .value = sunlight }, wet_light = { .value = 0 };
    create_LightOctree(&wet_light);
    for (byte x = 0; x < 4; x++) for (byte y = 0; y < 4; y++) for (byte z = 0; z < 4; z++) {
        set_LightOctree(&wet_light, zox_tst_wvf_depth, (byte3) { x, y, z }, 100 + y * 20 + z * 5);
    }
    const byte middle = OCTREE_INDEX(0, 0, 0), right = OCTREE_INDEX(1, 0, 0);
    const VoxelNode* voxels[27] = { NULL };
    const LightOctree* lights[27] = { NULL };
    spinlock free_lock;
    spinlock_init(&free_lock);
    spinlock* locks[27] = { NULL };
    voxels[middle] = &stone, voxels[right] = &water;
    lights[middle] = &sky, lights[right] = &wet_light;
    locks[middle] = locks[right] = &free_lock;
    const int mismatches = zox_tst_smooth_grid_mismatches(lights, locks, voxels, locks, &solidity, zox_tst_wvf_depth);
    zox_tst_check(!mismatches, "[%i] faces lit as if the water were stone", mismatches);
    collapse_LightOctree(&wet_light);
    dispose_TilemapUVs(&uvs);
    zox_delete(realm);
}
