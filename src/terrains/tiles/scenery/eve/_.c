// a chunk's tiles changed, or one's beside it
static void scenery2_chunk_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_add(it->entities[i], GenerateScenery2);
    }
}

static void zox_events_tile_scenery(ecs* world) {
    zox_observer(scenery2_chunk_event, EcsOnSet, [in] chunks2.TileNode, [none] chunks2.Chunk2);
    zox_on_add(scenery2_chunk_event, [none] chunks2.Chunk2, [none] core.Dirty);
}
