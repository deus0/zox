// tst: dungeon_chest_loot, a dungeon's chest gives its dungeon's loot (dungeon_chest_system, sys/chests.c)
//  - bare: a region (no Region tag: no region system takes it) of a dungeon with a chest, its group linked, and three chests'
//    vodes: in it, beside it in no dungeon, and in a chunk of no tunk
//  - spawned as the region generates: the first two wait, the third is done; the region done, all are, the first alone has
//    the dungeon's group. One spawned then, the region done before it, has it too
//  - run: bash bsh/tst.sh dungeon_chest_loot
static entity zox_tst_dcl_region, zox_tst_dcl_group, zox_tst_dcl_chunk, zox_tst_dcl_chests[4];
static const byte3 zox_tst_dcl_at = { 3, 4, 5 };

static entity zox_tst_dcl_chest(ecs* world, entity chunk, byte3 at) {
    const entity e = zox_new();
    zox_setv(e, VoxelLocalPosition, at);
    zox_set_link(world, e, ChunkLink, chunk);
    zox_setv(e, ChestOpen, 0);
    return e;
}

static entity zox_tst_dcl_spawn_chunk(ecs* world) {
    const entity e = zox_new();
    zox_setv(e, NodeDepth, 4);
    zox_setv(e, ChunkPosition, ((int3) { -2, -1, 3 }));
    return e;
}

static byte zox_tst_dungeon_chest_loot_ready(ecs* world) {
    const int3 at = { -2 * 16 + 3, -1 * 16 + 4, 3 * 16 + 5 };
    zox_tst_dcl_group = spawn_loot_group(world, zox_new(), "fixture group");
    zox_tst_dcl_region = zox_new();
    zox_add(zox_tst_dcl_region, Generating);
    const entity dungeon = zox_new();
    zox_add(dungeon, Dungeon);
    zox_setv(dungeon, DungeonBoundsMin, int3_sub(at, int3_single(4)));
    zox_setv(dungeon, DungeonBoundsMax, int3_add(at, int3_single(4)));
    zox_set_link(world, dungeon, LootLink, zox_tst_dcl_group);
    zox_set_parent(world, dungeon, zox_tst_dcl_region);
    const entity spot = zox_ins(world, prefab_dungeon_chest);
    zox_setv(spot, BlockPosition, at);
    zox_set_parent(world, spot, dungeon);
    const entity tunk = zox_new();
    zox_set_link(world, tunk, RegionLink, zox_tst_dcl_region);
    zox_tst_dcl_chunk = zox_tst_dcl_spawn_chunk(world);
    zox_set_link(world, zox_tst_dcl_chunk, TunkLink, tunk);
    zox_tst_dcl_chests[0] = zox_tst_dcl_chest(world, zox_tst_dcl_chunk, zox_tst_dcl_at);
    zox_tst_dcl_chests[1] = zox_tst_dcl_chest(world, zox_tst_dcl_chunk, (byte3) { 4, 4, 5 });
    zox_tst_dcl_chests[2] = zox_tst_dcl_chest(world, zox_tst_dcl_spawn_chunk(world), zox_tst_dcl_at);
    return 1;
}

static void zox_tst_dungeon_chest_loot_check(ecs* world) {
    zox_run(world, zox_id(dungeon_chest_system));
    for (byte i = 0; i < 3; i++) {
        zox_tst_check(zox_has(zox_tst_dcl_chests[i], Generating) == (i < 2), "as its region generates chest [%i] is wrong", i);
    }
    zox_remove(zox_tst_dcl_region, Generating);
    zox_tst_dcl_chests[3] = zox_tst_dcl_chest(world, zox_tst_dcl_chunk, zox_tst_dcl_at);
    zox_run(world, zox_id(dungeon_chest_system));
    for (byte i = 0; i < 4; i++) {
        zox_tst_check(!zox_has(zox_tst_dcl_chests[i], Generating), "chest [%i] can never be opened", i);
        zox_tst_check(zox_get_link(world, zox_tst_dcl_chests[i], LootLink) == (i % 3 ? 0 : zox_tst_dcl_group), "chest [%i] has the wrong loot", i);
    }
}
