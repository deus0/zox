// A graph with flows made: a group of flows (animations/com/flow.c), each frame a texture of its own drawn and uploaded once
//  - the graph is the same for all of them, a frame tells it which flow it's in (TextureFlowNodeLink) and how far through (FlowTurn)
//  - one for everything that looks the same: found by its graph and its seed, its owner's (a realm's, the colours its picks are)
static entity find_texture_group(ecs* world, entity owner, entity graph, lint seed) {
    iter children = zox_children(world, owner);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity e = children.entities[i];
            if (zox_has(e, TextureGroup) && zox_getv(e, Seed) == seed && zox_get_link(world, e, NodeGraphLink) == graph) {
                zox_children_end(children);
                return e;
            }
        }
    }
    return 0;
}

// a graph drawn once: a flow's node a turn through it, or still (node 0)
entity spawn_texture_frame(ecs* world, entity owner, entity graph, lint seed, entity node, float turn) {
    const entity e = spawn_texture(world, prefab_texture, zox_has(graph, TextureSize) ? zox_getv(graph, TextureSize) : int2_single(16));
    zox_setv(e, Seed, seed);
    zox_setv(e, FlowTurn, turn);
    if (node) {
        zox_link(world, e, TextureFlowNodeLink, node);
    }
    zox_link(world, e, TextureColorsLink, owner);
    zox_setv(e, TextureGPULink, 0);
    zox_add(e, PreInitialize);
    set_texture_graph(world, e, graph);
    return e;
}

entity spawn_texture_group(ecs* world, entity owner, entity graph, lint seed) {
    const entity made = find_texture_group(world, owner, graph, seed);
    if (made) {
        return made;
    }
    const entity e = zox_new();
    zox_add(e, TextureGroup);
    zox_setv(e, Seed, seed);
    zox_link(world, e, NodeGraphLink, graph);
    zox_set_parent(world, e, owner);
    const GraphStack* stack = graph_stack(world, graph);
    StackRun run = { .world = world, .stack = stack };
    byte flows = 0;
    for (int i = 0; i < stack->count; i++) {
        run.step = &stack->steps[i];
        const entity node = run.step->node;
        if (!zox_has(node, TextureFlowNode)) {
            continue;
        }
        const char* name = zox_get(node, ZoxName)->value;
        const char* label = strchr(name, ' ');
        const int count = int_min(texture_flow_most, int_max(1, texture_input_byte(&run, zox_id(PinCount), 1)));
        entity frames[texture_flow_most];
        for (int j = 0; j < count; j++) {
            frames[j] = spawn_texture_frame(world, owner, graph, seed, node, (float) j / count);
        }
        const entity flow = spawn_flow(world, e, label ? label + 1 : name, texture_input_float(&run, zox_id(PinB), 0), texture_input_float(&run, zox_id(PinC), 0), frames, count);
        if (texture_input_float(&run, zox_id(PinA), 0)) {
            zox_add(flow, FlowOnce);
        }
        flows++;
    }
    if (!flows) {       // a still picture
        const entity frame = spawn_texture_frame(world, owner, graph, seed, 0, 0);
        spawn_flow(world, e, "still", 0, 0, &frame, 1);
    }
    return e;
}
