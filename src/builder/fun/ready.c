// a build's graph by its name, not one that's in another
static entity builder_graph_find(ecs* world, const char* name) {
    entity_array_d* graphs = zox_each_collect(world, zox_id(BuilderGraph));
    entity found = 0;
    for (size_t i = 0; i < graphs->size; i++) {
        const entity graph = graphs->data[i], parent = zox_get_parent(world, graph);
        const byte inner = zox_valid(parent) && zox_has(parent, BuilderGraph);
        found = !inner && zox_has(graph, NodeGraph) && !strcmp(zox_get(graph, ZoxName)->value, name) ? graph : found;
    }
    dispose_entity_array_d(graphs);
    return found;
}

// whether all it needs is there, a graph with no stack to run given it for the next frame. missing: the name of a texture's that isn't
static byte builder_graph_ready(ecs* world, entity graph, const char** missing) {
    byte ready = zox_has(graph, GraphStack);
    if (!ready) {
        zox_add(graph, GraphStack);
    }
    for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
        if (zox_has(node, BuilderGraphNode)) {
            ready &= builder_graph_ready(world, zox_get_link(world, node, NodeGraphLink), missing);
        } else if (zox_has(node, BuilderTextureNode)) {
            const entity pin = find_node_pin(world, node, zox_id(NodeInput), zox_id(PinCalled));
            const char* name = pin ? zox_get(pin, ZoxName)->value : "";
            if (!find_texture_graph(world, name)) {
                *missing = name;
                ready = 0;
            }
        }
    }
    return ready;
}

// whether a build of a name can be made: its graph's file is read and every graph in it, a texture's too. who waits says so once
byte builder_ready(ecs* world, entity who, const char* name) {
    const entity graph = builder_graph_find(world, name);
    const char* missing = graph ? "" : name;
    const byte ready = graph && builder_graph_ready(world, graph, &missing);
    if (missing[0] && !zox_has(who, BuilderWaits)) {
        zox_logw("[build] [%s] waits for a graph called [%s]", name, missing);
        zox_add(who, BuilderWaits);
    }
    return ready;
}
