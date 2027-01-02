// A stacked graph run by its nodes' kinds (NodeStep on each kind's tag), the same for every module: sounds its first (2027-01-02)
//  - a runner is the entity it runs on (NodeGraphLink its graph), its own variables read before its graph's
//  - what a node makes is an entity, passed along the links: the nodes after it get it by their input (stack_input_link). The last node's is the runner
//  - the others are under the runner (NodePassed), of a prefab, there before the run: one made in a system isn't there till the merge after
//  - only as many as are read at once: a node writes over what nothing after it reads, so a kind reads all it needs of a place before it writes there
//  - a preview has one a node, its snapshot (NodeSnapshot), to look at

// node's step in stack, -1 if it isn't in it
static int graph_stack_at(const GraphStack* stack, entity node) {
    for (int i = 0; i < stack->count; i++) {
        if (stack->steps[i].node == node) {
            return i;
        }
    }
    return -1;
}

// the entity node makes in run, 0 if it's not one before run's step
static entity node_run_made(const StackRun* run, entity node) {
    const int at = graph_stack_at(run->stack, node);
    return at >= 0 && run->stack->steps + at < run->step ? run->made[at] : 0;
}

// the entity run's step is to make
entity node_run_making(const StackRun* run) {
    return run->made[run->step - run->stack->steps];
}

// which entity each of stack's steps makes (places, 0 the runner): how many there are
static int node_run_places(ecs* world, const GraphStack* stack, byte* places) {
    int last[node_stack_max];       // the last step that reads it
    StackRun run = { .world = world, .stack = stack };
    for (int i = 0; i < stack->count; i++) {
        StackInput inputs[node_variables_max];
        run.step = &stack->steps[i];
        last[i] = i;
        const int count = stack_inputs(&run, zox_id(NodeInput), inputs, node_variables_max);
        for (int j = 0; j < count; j++) {
            const entity source = inputs[j].source;
            const int from = source && zox_has(source, NodeOutput) ? graph_stack_at(stack, zox_get_parent(world, source)) : -1;
            if (from >= 0 && from < i) {
                last[from] = i;
            }
        }
    }
    int most = 0;
    for (int i = 0; i < stack->count; i++) {
        byte held[node_stack_max] = { 0 };
        for (int j = 0; j < i; j++) {
            held[places[j]] |= last[j] > i;
        }
        places[i] = 0;
        while (held[places[i]]) {
            places[i]++;
        }
        most = int_max(most, places[i] + 1);
    }
    // the last one's is the runner
    const byte end = stack->count ? places[stack->count - 1] : 0;
    for (int i = 0; i < stack->count; i++) {
        places[i] = places[i] == end ? 0 : places[i] ? places[i] : end;
    }
    return most;
}

// whether every node of graph has a function to run
byte node_graph_runs(ecs* world, entity graph) {
    const GraphStack* stack = graph_stack(world, graph);
    for (int i = 0; i < stack->count; i++) {
        if (!zox_get_id_with(world, stack->steps[i].node, zox_id(NodeStep))) {
            return 0;
        }
    }
    return stack->count != 0;
}

// e to run graph, what its nodes pass along made of prefab under it: one each (snapshots, to look at), or what it needs
void spawn_node_run(ecs* world, entity e, entity graph, entity prefab, byte snapshots) {
    const GraphStack* stack = graph_stack(world, graph);        // compiled here, on the main thread: workers only read it
    zox_set_link(world, e, NodeGraphLink, graph);
    if (snapshots) {
        zox_add(e, StackSnapshots);
        for (int i = 0; i < stack->count; i++) {
            zox_apply_prefab(spawn_node_snapshot(world, e, stack->steps[i].node), prefab);
        }
        return;
    }
    byte places[node_stack_max];
    const int count = node_run_places(world, stack, places);
    for (int i = 1; i < count; i++) {
        const entity passed = zox_ins(world, prefab);
        zox_add(passed, NodePassed);
        zox_set_parent_non_fragment(world, passed, e);
    }
}

// what each of stack's steps makes in e's run: 0 if they aren't all there
static byte node_run_find(ecs* world, entity e, const GraphStack* stack, entity* made) {
    byte places[node_stack_max];
    entity passed[node_stack_max];
    const byte snapshots = zox_has(e, StackSnapshots);
    const int needs = snapshots ? 0 : node_run_places(world, stack, places) - 1;
    if (needs > 0 && (int) zox_get_children_by_id(world, e, passed, node_stack_max, zox_id(NodePassed)) < needs) {
        return 0;
    }
    for (int i = 0; i < stack->count; i++) {
        const entity node = stack->steps[i].node, original = snapshots ? zox_get_link(world, node, NodePreviewOriginalLink) : 0;
        made[i] = snapshots ? find_node_snapshot(world, e, original ? original : node) : places[i] ? passed[places[i] - 1] : e;
        if (!made[i]) {
            return 0;
        }
    }
    return 1;
}

// e's graph run on it, all at once: 0 if it isn't compiled, what it passes isn't there, or a node has no function
byte node_run(ecs* world, entity e) {
    const entity graph = zox_get_link(world, e, NodeGraphLink);
    const GraphStack* stack = zox_valid(graph) ? zox_get(graph, GraphStack) : NULL;
    entity made[node_stack_max];
    if (!stack || !stack->count || stack->graph != graph || !node_run_find(world, e, stack, made)) {
        return 0;
    }
    StackRun run = { .world = world, .stack = stack, .own = e, .made = made };
    for (int i = 0; i < stack->count; i++) {
        run.step = &stack->steps[i];
        const entity kind = zox_get_id_with(world, run.step->node, zox_id(NodeStep));
        if (!kind) {
            zox_loge("[node_run] [%s] has no function", zox_getn(run.step->node));
            return 0;
        }
        zox_get(kind, NodeStep)->value(&run);
    }
    return 1;
}

// what its nodes passed along deleted
void node_run_end(ecs* world, entity e) {
    entity passed[node_stack_max];
    const int count = zox_get_children_by_id(world, e, passed, node_stack_max, zox_id(NodePassed));
    for (int i = 0; i < count; i++) {
        zox_delete(passed[i]);
    }
}
