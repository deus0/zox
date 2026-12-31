// a fixture and tst: tree_blocks, a grown tree's blocks drawn into two chunks stacked, their tunk's maps set by hand
//  (vegetation_chunk3_system, fun/trees.c)
//  - its base the tree's block, over it fillers each leading to the one under it, as many as its model's trunk goes up to its
//    fork, across the chunks' edge; nothing else: its crown is walked through
//  - the chunks deleted and made again: the same blocks and block data
//  - run: bash bsh/tst.sh tree_blocks
#define zox_tst_stem_at 8
#define zox_tst_stem_ground 12
static entity zox_tst_stem_terrain, zox_tst_stem_tunk, zox_tst_stem_tree, zox_tst_stem_chunks[2];
static entity zox_tst_stem_voxels[2][32 * 32 * 32];
static byte zox_tst_stem_round, zox_tst_stem_datas[2][32 * 32 * 32];

// a tree's block of a realm, trees grown by a graph of limbs: a trunk that forks half way up, a clump on each branch
entity zox_tst_tree_block(ecs* world, entity realm, entity biome) {
    const LimbsLook trunk = { .length = { 0.45f, 0.55f }, .radius = 0.06f, .tip = 0.6f, .spread = { 4, 10 }, .wander = 0.06f,
        .bark = 0.5f, .pieces = 4, .bones = 4 };
    const LimbsLook branches = { .count = { 4, 5 }, .length = { 0.4f, 0.5f }, .radius = 0.6f, .tip = 0.6f, .from = { 0.6f, 1 },
        .spread = { 50, 70 }, .pieces = 2, .bones = 1 };
    const entity graph = spawn_model_graph(world, realm, "tst tree", 0);
    entity last = graph;
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1 });
    const entity first = block_graph_limbs(world, &last, 0, &trunk);
    block_graph_clumps(world, &last, block_graph_limbs(world, &last, first, &branches), (float2) { 0.08f, 0.1f }, 0.4f, 0.9f);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    const entity group = zox_ins(world, prefab_model_group);
    zox_setv(group, MaxRenderDepth, 5);
    zox_set_parent(world, group, realm);
    for (int i = 0; i < 3; i++) {
        const entity model = spawn_model_lods_generated(world, realm, "tst tree", graph, color_green, 5, 40 + i);
        zox_setv(model, BlockScale, 16 * vox_scale_at(5));
        zox_set_parent(world, model, group);
    }
    const entity block = zox_tst_blocks_add(world, realm, zox_block_material_solid, color_green);
    add_to_BlockLinks(zox_getm(biome, BlockLinks), block);
    zox_add(block, BlockTree);
    zox_add(block, BlockVox);
    zox_setv(block, BlockModel, zox_block_vox);
    zox_setv(block, BlockSize, ((int3) { 1, 16, 1 }));
    zox_setv(block, Radius, 3);
    zox_link(world, block, BlockPrefabLink, prefab_block_vox_instanced);
    zox_set_link(world, block, ModelLink, group);
    zox_link(world, block, BlockUniqueGraph, graph);
    return block;
}

static void zox_tst_stem_world(ecs* world) {
    world_height_default = 1;
    const entity realm = zox_tst_blocks_manager(world);
    const entity biome = zox_ins(world, prefab_biome);
    zox_set_parent(world, biome, realm);
    zox_setv(realm, BiomeLinks, 0);
    add_to_BiomeLinks(zox_getm(realm, BiomeLinks), biome);
    zox_tst_stem_tree = zox_tst_tree_block(world, realm, biome);
    zox_add(zox_tst_blocks_add(world, realm, zox_block_material_solid, color_white), BlockFiller);
    zox_tst_blocks_tilemap(world, realm);
    zox_tst_stem_terrain = spawn_terrain(world, realm, 666);
    const byte depth = zox_getv(zox_tst_stem_terrain, NodeDepth), length = octree_size(depth);
    const entity tunk = zox_tst_stem_tunk = zox_ins(world, prefab_tunk2);
    zox_set_parent(world, tunk, zox_tst_stem_terrain);
    zox_setv(tunk, TunkPosition, int2_zero);
    zox_setv(tunk, TunkLod, depth);
    zox_setv(tunk, RenderDistance, 0);
    byte heights[length * length], biomes[length * length], vegetation[length * length];
    memset(heights, zox_tst_stem_ground, sizeof(heights));
    memset(biomes, 0, sizeof(biomes));
    memset(vegetation, zox_vegetation_dirt, sizeof(vegetation));
    vegetation[int2_array_index(int2_single(zox_tst_stem_at), int2_single(length))] = zox_vegetation_trees;
    from_array_HeightMap(zox_getm(tunk, HeightMap), depth, heights);
    from_array_BiomeMap(zox_getm(tunk, BiomeMap), depth, biomes);
    from_array_VegetationMap(zox_getm(tunk, VegetationMap), depth, vegetation);
}

static void zox_tst_stem_spawn_chunks(ecs* world) {
    for (int k = 0; k < 2; k++) {
        const entity chunk = zox_tst_stem_chunks[k] = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_stem_terrain,
            (int3) { 0, k, 0 }, zox_getv(zox_tst_stem_terrain, NodeDepth));
        zox_add(chunk, TerrainChunk);
        zox_setv(chunk, BlockDatas, 0);
        zox_set_link(world, chunk, TunkLink, zox_tst_stem_tunk);
        const entity done[] = { zox_id(GenerateLandfill) };
        zox_tst_generate_from(world, chunk, done, 1);
    }
}

// every voxel and its block data, up the two chunks
static void zox_tst_stem_read(ecs* world, byte round) {
    const byte depth = zox_getv(zox_tst_stem_terrain, NodeDepth), length = octree_size(depth);
    for (int k = 0; k < 2; k++)
    for (int y = 0; y < length; y++) for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int index = ((k * length + y) * length + x) * length + z;
        const byte3 at = { x, y, z };
        zox_tst_stem_voxels[round][index] = chunk_voxel(chunk_voxels_of(world, zox_tst_stem_chunks[k]), depth, at);
        zox_tst_stem_datas[round][index] = get_block_data(zox_get(zox_tst_stem_chunks[k], BlockDatas), at);
    }
}

static byte zox_tst_tree_blocks_ready(ecs* world) {
    if (!zox_tst_stem_terrain) {
        zox_tst_stem_world(world);
        zox_tst_stem_spawn_chunks(world);
        return 0;
    }
    zox_tst_waiting = "the trees grown and the chunks' vegetation";
    if (zox_has(zox_tst_stem_chunks[0], GenerateVegetation) || zox_has(zox_tst_stem_chunks[1], GenerateVegetation)) {
        return 0;
    }
    zox_tst_stem_read(world, zox_tst_stem_round);
    if (zox_tst_stem_round++) {
        return 1;
    }
    zox_delete(zox_tst_stem_chunks[0]);
    zox_delete(zox_tst_stem_chunks[1]);
    zox_tst_stem_spawn_chunks(world);
    return 0;
}

static void zox_tst_tree_blocks_check(ecs* world) {
    const int length = octree_size(zox_getv(zox_tst_stem_terrain, NodeDepth));
    const int3 base = { zox_tst_stem_at, zox_tst_stem_ground + 1, zox_tst_stem_at };
    const entity tree = zox_tst_stem_tree, *voxels = zox_tst_stem_voxels[0];
    const byte* datas = zox_tst_stem_datas[0];
    const int height = grown_tree_height(world, zox_tst_stem_tree, base);
    int blocks = 0, led = 0;
    for (int i = 0; i < 2 * length * length * length; i++) {
        blocks += voxels[i] != 0;
        if (!voxels[i] || voxels[i] == tree) {
            continue;
        }
        int3 at = { i / length % length, i / length / length, i % length };
        entity voxel = voxels[i];
        byte steps = 0;
        while (voxel && voxel != tree && block_filler_step(datas[(at.y * length + at.x) * length + at.z], steps, &at)) {
            voxel = voxels[(at.y * length + at.x) * length + at.z];
            steps++;
        }
        led += voxel == tree && steps == i / length / length - base.y;
    }
    zox_log("[tst] a trunk of [%i] blocks", height);
    zox_tst_check(height > 3 && base.y + height > length, "a trunk of [%i] on [%i] doesn't cross the chunks' edge", height, base.y);
    zox_tst_check(voxels[(base.y * length + base.x) * length + base.z] == tree, "its base isn't the tree's block");
    zox_tst_check(blocks == height, "[%i] blocks, its trunk is [%i]", blocks, height);
    zox_tst_check(led == height - 1, "[%i] of [%i] fillers lead down to its base block by block", led, height - 1);
    zox_tst_check(!memcmp(zox_tst_stem_voxels[0], zox_tst_stem_voxels[1], sizeof(zox_tst_stem_voxels[0])) &&
        !memcmp(zox_tst_stem_datas[0], zox_tst_stem_datas[1], sizeof(zox_tst_stem_datas[0])), "its chunks made again, it's another");
}

void zox_tsts_trees(ecs* world) {
    (void) world;
    zox_tst_add("tree_blocks", zox_tst_tree_blocks_ready, zox_tst_tree_blocks_check, 10);
    zox_tst_set_setup("tree_blocks", NULL, 1);
}
