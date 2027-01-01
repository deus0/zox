// the graph e is in: its NodeGraph ancestor, else its topmost node (a graph that's only its first node)
entity get_nodegraph_root(ecs* world, entity e) {
    entity root = 0;
    for (int depth = 0; zox_valid(e) && depth < 1024; depth++, e = zox_get_parent(world, e)) {
        if (zox_has(e, NodeGraph) || zox_has(e, Brain)) {
            return e;
        }
        if (zox_has(e, Node)) {
            root = e;
        } else if (root) {
            break;
        }
    }
    return root;
}

// where it starts: a graph at what it links to, or one that is only its first node there
static entity_array_d* nodegraph_starts(ecs* world, entity root) {
    entity_array_d* starts = create_entity_array_d(initial_dynamic_array_size);
    if (zox_has(root, Brain)) {
        brain_view_starts(world, root, starts);
    } else if (zox_has(root, NodeGraph)) {
        zox_each_link(world, root, NodeLink, start) {
            entity_array_d_add(starts, start);
        }
    } else if (zox_valid(root)) {
        entity_array_d_add(starts, root);
    }
    return starts;
}

// what comes after a node
static entity_array_d* nodegraph_next(ecs* world, entity node) {
    entity_array_d* next = create_entity_array_d(initial_dynamic_array_size);
    if (brain_view_part(world, node)) {
        brain_view_next(world, zox_get_parent(world, node), node, next);
    } else {
        zox_each_link(world, node, NodeLink, e) {
            entity_array_d_add(next, e);
        }
    }
    return next;
}

typedef struct {
    entity node;
    int column;
    int row;
    int lift;       // pixels down from its row's place
    int width;
    int pin_width[2];
    byte properties_open;
    int2 at;        // where it's drawn: its place, clear of the others' cards (nodegraph_spread)
    int below;      // its card's, under at
} NodegraphViewNode;

zoxel_dynamic_array(NodegraphViewNode)

static void nodegraph_view_add(NodegraphViewNode_array_d* nodes, entity node, int column) {
    int row = 0;
    for (size_t i = 0; i < nodes->size; i++) {
        if (nodes->data[i].node == node) {
            return;
        }
        row += nodes->data[i].column == column;
    }
    NodegraphViewNode_array_d_add(nodes, ((NodegraphViewNode) { .node = node, .column = column, .row = row }));
}

// each of them, then those are let go
static void nodegraph_view_add_all(NodegraphViewNode_array_d* nodes, entity_array_d* added, int column) {
    for (size_t i = 0; i < added->size; i++) {
        nodegraph_view_add(nodes, added->data[i], column);
    }
    dispose_entity_array_d(added);
}

static size_t nodegraph_view_index(const NodegraphViewNode_array_d* nodes, entity node) {
    size_t i = 0;
    while (i < nodes->size && nodes->data[i].node != node) {
        i++;
    }
    return i;
}

// A shared successor goes after all its predecessors. Cyclic graphs keep the
// breadth-first layout, including their visibly backward edges.
static void nodegraph_view_rank(ecs* world, NodegraphViewNode_array_d* nodes) {
    if (!nodes->size) {
        return;
    }
    int* incoming = calloc(nodes->size, sizeof(int));
    int* rank = calloc(nodes->size, sizeof(int));
    if (!incoming || !rank) {
        free(rank);
        free(incoming);
        return;
    }
    for (size_t i = 0; i < nodes->size; i++) {
        entity_array_d* next = nodegraph_next(world, nodes->data[i].node);
        for (size_t j = 0; j < next->size; j++) {
            incoming[nodegraph_view_index(nodes, next->data[j])]++;
        }
        dispose_entity_array_d(next);
    }
    size_t visited = 0;
    for (; visited < nodes->size; visited++) {
        size_t i = 0;
        while (i < nodes->size && incoming[i]) {
            i++;
        }
        if (i == nodes->size) {
            break;
        }
        incoming[i] = -1;
        entity_array_d* next = nodegraph_next(world, nodes->data[i].node);
        for (size_t k = 0; k < next->size; k++) {
            const size_t j = nodegraph_view_index(nodes, next->data[k]);
            rank[j] = int_max(rank[j], rank[i] + 1);
            incoming[j]--;
        }
        dispose_entity_array_d(next);
    }
    if (visited == nodes->size) {
        memset(incoming, 0, nodes->size * sizeof(int));
        for (size_t i = 0; i < nodes->size; i++) {
            nodes->data[i].column = rank[i];
            nodes->data[i].row = incoming[rank[i]]++;
        }
    }
    free(rank);
    free(incoming);
}

static NodegraphViewNode_array_d* nodegraph_view_collect(ecs* world, entity root) {
    NodegraphViewNode_array_d* nodes = create_NodegraphViewNode_array_d(initial_dynamic_array_size);
    nodegraph_view_add_all(nodes, nodegraph_starts(world, root), 0);
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        nodegraph_view_add_all(nodes, nodegraph_next(world, node.node), node.column + 1);
    }
    nodegraph_view_rank(world, nodes);
    return nodes;
}

int get_nodegraph_view_nodes(ecs* world, entity root, NodegraphViewNode* nodes, int max) {
    NodegraphViewNode_array_d* collected = nodegraph_view_collect(world, root);
    const int count = int_min(max, collected->size);
    memcpy(nodes, collected->data, count * sizeof(*nodes));
    dispose_NodegraphViewNode_array_d(collected);
    return count;
}

static void nodegraph_view_collect_loose(ecs* world, entity graph, NodegraphViewNode_array_d* nodes) {
    if (zox_has(graph, Brain)) {
        entity_array_d* loose = create_entity_array_d(initial_dynamic_array_size);
        brain_view_loose(world, graph, loose);
        nodegraph_view_add_all(nodes, loose, 0);
    } else if (zox_has(graph, NodeGraph)) {
        const size_t linked = nodes->size;
        nodegraph_view_add_all(nodes, zox_children_collect(world, graph, zox_id(Node)), 0);
        for (size_t i = linked; i < nodes->size; i++) {
            const NodegraphViewNode node = nodes->data[i];
            nodegraph_view_add_all(nodes, nodegraph_next(world, node.node), node.column + 1);
        }
    }
}

static byte nodegraph_reaches(ecs* world, entity root, entity node) {
    NodegraphViewNode_array_d* reachable = nodegraph_view_collect(world, root);
    const byte found = nodegraph_view_index(reachable, node) < reachable->size;
    dispose_NodegraphViewNode_array_d(reachable);
    return found;
}

// run as a stack: its nodes one chain from its one start
static byte nodegraph_stacked(ecs* world, entity graph) {
    return zox_has(graph, ModelGraph) || zox_has(graph, NodeGraphStacked);
}

static byte nodegraph_has_stack_room(ecs* world, entity graph) {
    if (!nodegraph_stacked(world, graph)) {
        return 1;
    }
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, graph);
    const byte room = nodes->size < node_stack_max;
    dispose_NodegraphViewNode_array_d(nodes);
    if (!room) {
        zox_loge("[nodegraph] [%s] has [%i] nodes, no room for more", zox_getn(graph), node_stack_max);
    }
    return room;
}

// a graph's end: nothing follows it
static byte nodegraph_terminal(ecs* world, entity node) {
    return zox_has(node, ModelEndNode) || zox_has(node, TextureOutputNode) || zox_has(node, SoundOutputNode);
}

// one that shows what its graph makes, a picture
static byte nodegraph_pictured(ecs* world, entity node) {
    return nodegraph_terminal(world, node) && !zox_has(node, SoundOutputNode);
}
