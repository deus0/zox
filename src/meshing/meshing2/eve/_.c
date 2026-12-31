// a chunk's tiles changed, or one's beside it: all its meshes again
static void tile_mesh2_changed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_each_child(world, it->entities[i], zox_id(ChunkMaterial), chunk_material) {
            zox_each_child(world, chunk_material, zox_id(TileMesh2), mesh) {
                generate_begin(world, mesh, zox_id(GenerateTileMesh2));
            }
        }
    }
}

static void zox_events_meshing2(ecs* world) {
    zox_observer(tile_mesh2_changed_event, EcsOnSet, [in] chunks2.TileNode, [none] chunks2.Chunk2);
    zox_on_add(tile_mesh2_changed_event, [none] chunks2.Chunk2, [none] core.Dirty);     // a tile beside it changed
}
