// a graph in another (a stacked graph's, NodeGraphNode): all the steps of the graph its name says, where it is among its own
//  - in a file "graph <name>", so its name is "graph <name>": found as it runs, files are read in any order
//  - run by its module's runner (textures' sys/sub.c), a StackRun of its own whose outer is the run it's in
#define node_sub_graph_word "graph "
#define node_sub_graphs_deep 8      // one in another, looked at

// the graph of kind (TextureGraph) that node's name says, 0 if there's none
static entity node_sub_graph_named(ecs* world, entity node, entity kind) {
    const char* name = zox_get(node, ZoxName)->value;
    const size_t length = strlen(node_sub_graph_word);
    if (strncmp(name, node_sub_graph_word, length)) {
        return 0;
    }
    entity_array_d* graphs = zox_each_collect(world, kind);
    entity found = 0;
    for (size_t i = 0; i < graphs->size; i++) {
        found = zox_has(graphs->data[i], NodeGraph) && !strcmp(zox_get(graphs->data[i], ZoxName)->value, name + length) ? graphs->data[i] : found;
    }
    dispose_entity_array_d(graphs);
    return found;
}

// the graph run's step runs, 0 and an error if there's none, or if it's one that it's in
entity node_sub_graph(const StackRun* run, entity kind) {
    ecs* world = run->world;
    const entity graph = node_sub_graph_named(world, run->step->node, kind);
    if (!graph) {
        zox_loge("[graph] [%s]: there's none called that", zox_get(run->step->node, ZoxName)->value);
        return 0;
    }
    for (const StackRun* in = run; in; in = in->outer) {
        if (in->stack && in->stack->graph == graph) {
            zox_loge("[graph] [%s] is in itself", zox_get(graph, ZoxName)->value);
            return 0;
        }
    }
    return graph;
}

// whether all the graphs in graph have a stack to run, one that hasn't (a loaded one's, not saved) given it for the next frame
byte node_sub_graphs_ready(ecs* world, entity graph, entity kind, byte deep) {
    if (!zox_has(graph, GraphStack)) {
        zox_add(graph, GraphStack);
        return 0;
    }
    byte ready = 1;
    const GraphStack* stack = graph_stack(world, graph);
    for (int i = 0; i < stack->count && deep < node_sub_graphs_deep; i++) {
        const entity in = zox_has(stack->steps[i].node, NodeGraphNode) ? node_sub_graph_named(world, stack->steps[i].node, kind) : 0;
        ready &= !in || node_sub_graphs_ready(world, in, kind, deep + 1);
    }
    return ready;
}
