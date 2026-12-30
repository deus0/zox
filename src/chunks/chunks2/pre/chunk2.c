static entity spawn_prefab_chunk2(ecs* world) {
    zox_prefab();
    zox_prefab_name("chunk2");
    zox_add(e, Chunk2);
    zox_setv(e, NodeDepth, chunk2_depth);
    zox_add(e, TileNode);
    zox_add(e, Chunk2Entities);
    return e;
}

static entity spawn_prefab_chunk2_parent(ecs* world) {
    zox_prefab();
    zox_prefab_name("chunk2_parent");
    zox_add(e, Chunk2Parent);
    zox_setv(e, ClockTime, 0);      // its owner's (ClockLink), what's on it goes by it
    zox_setv(e, ClockDelta, 0);
    return e;
}
