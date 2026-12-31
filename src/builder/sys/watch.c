// A build's file saved while it's there: it's read again and the build made of it, in the open game. A wrong one is said, and what was there stays
#define builder_watch_pieces 1024

static void builder_build_again(ecs* world, entity build) {
    entity pieces[builder_watch_pieces];
    const int count = zox_get_children_by_id(world, build, pieces, builder_watch_pieces, zox_id(BuilderPiece));
    for (int i = 0; i < count; i++) {
        zox_delete(pieces[i]);
    }
    zox_remove(build, BuilderDone);     // builder_build_system's again
}

// a graph whose file, or one in it, was written since: the builds of its name made again
static void builder_graph_watch(ecs* world, entity graph) {
    const entity parent = zox_get_parent(world, graph);
    char name[64];
    if (!zox_has(graph, GraphFileTime) || (zox_valid(parent) && zox_has(parent, BuilderGraph)) || !nodegraph_changed(world, graph)) {
        return;
    }
    snprintf(name, sizeof(name), "%s", zox_get(graph, ZoxName)->value);
    if (!nodegraph_reread(world, graph)) {
        return;
    }
    entity_array_d* builds = zox_each_collect(world, zox_id(Build));
    for (size_t i = 0; i < builds->size; i++) {
        if (zox_has(builds->data[i], BuilderDone) && !strcmp(zox_get(builds->data[i], ZoxName)->value, name)) {
            builder_build_again(world, builds->data[i]);
        }
    }
    dispose_entity_array_d(builds);
    zox_log("[build] [%s] is read again", name);
}

// one of them a frame
void builder_watch_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    entity_array_d* graphs = zox_each_collect(world, zox_id(BuilderGraph));
    if (graphs->size) {
        builder_graph_watch(world, graphs->data[zox_get_frames_count(world) % graphs->size]);
    }
    dispose_entity_array_d(graphs);
    zox_sys_on_end();
} zoxd_system(builder_watch_system);
