// tst: npc_step, an npc hops up only a solid block at its feet with room above it (step_ahead, items/fun/step.c)
//  - bare: a terrain of one chunk, a stone and a plant (walked through) its realm's; the npc a block before each
//  - stairs its feet climb; it hopped at every plant, vine and bone in its way
//  - run: bash bsh/tst.sh npc_step
static void zox_tst_step_check(ecs* world) {
    const entity realm = zox_new(), terrain = zox_new(), chunk = zox_new(), stone = zox_new(), plant = zox_new(), stairs = zox_new();
    zox_setv(stone, BlockCollider, zox_block_solid);
    zox_setv(plant, BlockCollider, zox_block_air);
    zox_setv(stairs, BlockCollider, zox_block_stairs);
    BlockLinks blocks = { 0 };
    add_to_BlockLinks(&blocks, stone);
    add_to_BlockLinks(&blocks, plant);
    add_to_BlockLinks(&blocks, stairs);
    zox_set_ptr(realm, BlockLinks, blocks);
    const byte depth = 2;
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, depth);
    zox_link(world, terrain, RealmLink, realm);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    zox_setv(chunk, NodeDepth, depth);
    zox_setv(chunk, VoxelNode, 0);
    zox_set(chunk, ChunkBlocks, { 0 });
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, chunk);
    const entity e = zox_new();
    zox_link(world, e, TerrainLink, terrain);
    zox_setv(e, Position3D, ((float3) { 1.5f, 0.9f, 1.5f }));
    zox_setv(e, Bounds3D, ((float3) { 0.3f, 0.9f, 0.3f }));
    zox_setv(e, Velocity3D, float3_zero);
    const struct { const char* name; entity step, above; byte hops; } cases[] = {
        { "nothing", 0, 0, 0 }, { "a stone", stone, 0, 1 }, { "a plant", plant, 0, 0 }, { "two stones", stone, stone, 0 },
        { "a stone with a plant on it", stone, plant, 1 }, { "stairs", stairs, 0, 0 },
    };
    for (byte i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        const chunk_voxels voxels = chunk_voxels_of(world, chunk);
        set_chunk_voxel(voxels, depth, (byte3) { 1, 0, 2 }, cases[i].step, 0);
        set_chunk_voxel(voxels, depth, (byte3) { 1, 1, 2 }, cases[i].above, 0);
        const byte hops = step_ahead(world, e, (float3) { 0, 0, 1 });
        zox_tst_check(hops == cases[i].hops, "before [%s] it hops [%i]", cases[i].name, hops);
    }
}
