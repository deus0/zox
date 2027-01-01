// A graph's nodes run one after another, and a graph in it as one of them
// graph's nodes in order, from origin. by: the turn of the node it's another file's graph of, whose wires its values are given, NULL it's the build's own
static void builder_graph_steps(builder_run* run, entity graph, builder_place origin, const StackRun* by) {
    ecs* world = run->world;
    const GraphStack* stack = graph_stack(world, graph);
    builder_value* values = builder_new(node_stack_variables, sizeof(builder_value));       // what its variables have
    StackSlot* numbers = builder_new(node_stack_variables, sizeof(StackSlot));
    if (by) {
        node_values_given(by, stack, numbers);
    }
    for (int i = 0; i < stack->count; i++) {
        const StackRun turn = { world, &stack->steps[i], numbers, stack->variables_count, 0, stack, by };
        const entity kind = node_kind(world, turn.step->node);
        const builder_step step = { run, &turn, values, &origin };
        const int pieces = run->pieces_count;
        if (kind && zox_has(kind, BuilderKind)) {
            zox_get(kind, BuilderKind)->step(&step);
            if (run->preview && !by) {
                builder_step_picture(&step, pieces);
            }
        } else if (!node_number_step(&turn, numbers)) {
            builder_refuse(&step, "a build has no such node");
        }
    }
    zox_free(values);
    zox_free(numbers);
}

// another file's graph, at its line's place in this one: what it places is its own
static void builder_graph_step(const builder_step* s) {
    ecs* world = s->run->world;
    const builder_place place = builder_place_of(s);
    builder_graph_steps(s->run, zox_get_link(world, s->stack->step->node, NodeGraphLink), builder_place_in(s->origin, &place), s->stack);
}

// another file's graph as one thing: at its line's place, all it places under that. It has its line's kind, for a module to find it by (bones: a thigh)
void builder_group_step(const builder_step* s) {
    ecs* world = s->run->world;
    builder_run* run = s->run;
    const entity node = s->stack->step->node;
    const builder_place place = builder_place_of(s);
    const int group = builder_piece_add(s, NULL, builder_place_in(s->origin, &place), -1, -1, 0);
    run->pieces[group].kind = node_kind(world, node);
    builder_graph_steps(run, zox_get_link(world, node, NodeGraphLink), builder_place_none, s->stack);
    for (int i = group + 1; i < run->pieces_count; i++) {
        run->pieces[i].parent = run->pieces[i].parent < 0 ? group : run->pieces[i].parent;
    }
}

// all a graph would place, where it would, as one geometry with its materials. The caller frees it
static builder_geometry builder_graph_shape(builder_run* run, entity graph, const StackRun* by) {
    const int first = run->pieces_count;
    builder_geometry all = { 0 };
    run->parts++;
    builder_graph_steps(run, graph, builder_place_none, by);
    run->parts--;
    for (int i = first; i < run->pieces_count; i++) {
        const builder_piece* piece = &run->pieces[i];
        const builder_place at = builder_piece_place(run, i);
        const int solids = all.solids_count;
        if (piece->mesh && piece->mesh->shape) {
            builder_geometry_add_at(&all, piece->mesh->shape, &at);
            all.solids_count = piece->solid ? all.solids_count : solids;
        }
    }
    run->pieces_count = first;
    return all;
}

// another file's as one: a model a part of another, to be repeated, bent or cut
static void builder_part_step(const builder_step* s) {
    ecs* world = s->run->world;
    builder_geometry all = builder_graph_shape(s->run, zox_get_link(world, s->stack->step->node, NodeGraphLink), s->stack);
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        *g = all;
    } else {
        builder_geometry_free(&all);
    }
}
