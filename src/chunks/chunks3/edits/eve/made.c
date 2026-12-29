// a chunk that's made has its place's edits put in it
void chunk_edits_made_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity terrain = zox_get_parent(world, e);
        const entity kept = zox_valid(terrain) && zox_has(e, ChunkPosition) ? terrain_edits_at(world, terrain, zox_getv(e, ChunkPosition)) : 0;
        if (kept && zox_has(e, HeardSwitches) && zox_getv(e, NodeDepth) == zox_getv(terrain, NodeDepth) &&
            chunk_put_edits(world, e, zox_getm(kept, ChunkEdits)))
        {
            zox_add(kept, EditsUnsaved);
        }
    }
}
