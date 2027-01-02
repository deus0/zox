// tst: dungeon_core_builds, a dungeon's core beside land not loaded waits, the others still build (dungeon_block_system)
//  - bare: a terrain with two chunks of air far apart, all round each not loaded; a core at the corner of the first (made first,
//    so walked first), one in the middle of the second, both with their timers fired
//  - run up to 20 times: a core digs instead 3 in 100 times, which places nothing in air
//  - run: bash bsh/tst.sh dungeon_core_builds
static entity zox_tst_dcb_chunk(ecs* world, entity terrain, int3 position) {
    const entity e = zox_new();
    zox_set_parent(world, e, terrain);
    zox_setv(e, NodeDepth, 4);
    zox_setv(e, ChunkSize, int3_single(16));
    zox_setv(e, ChunkPosition, position);
    zox_add(e, VoxelNode);
    zox_set(e, ChunkBlocks, { 0 });
    zox_set(e, VoxelNodeQueue, { 0 });
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, position, e);
    return e;
}

static void zox_tst_dcb_core(ecs* world, entity chunk, entity wall, byte3 at) {
    const entity e = zox_new();
    zox_add(e, BlockDungeon);
    zox_setv(e, TimerState, 1);
    zox_setv(e, DungeonWallType, wall);
    zox_setv(e, VoxelLocalPosition, at);
    zox_set_link(world, e, ChunkLink, chunk);
}

static void zox_tst_dungeon_core_builds_check(ecs* world) {
    const entity terrain = zox_new(), wall = zox_new();
    zox_setv(terrain, NodeDepth, 4);
    ChunkLinks links = { .value = create_int3_hashmap(8) };
    zox_set_ptr(terrain, ChunkLinks, links);
    const entity edge = zox_tst_dcb_chunk(world, terrain, int3_zero);
    const entity inside = zox_tst_dcb_chunk(world, terrain, (int3) { 9, 0, 9 });
    zox_tst_dcb_core(world, edge, wall, byte3_zero);
    zox_tst_dcb_core(world, inside, wall, (byte3) { 8, 4, 8 });
    for (byte i = 0; i < 20 && !zox_get(inside, VoxelNodeQueue)->count; i++) {
        zox_run(world, zox_id(dungeon_block_system));
    }
    zox_tst_check(!zox_get(edge, VoxelNodeQueue)->count, "the core beside land not loaded built");
    zox_tst_check(zox_get(inside, VoxelNodeQueue)->count, "a core beside land not loaded stopped another from building");
}
