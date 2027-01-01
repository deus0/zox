void zox_events_chunks3(ecs* world) {
    zox_observer(chunk_entities_distance_event, EcsOnSet, [in] rendering.RenderDistance);
}