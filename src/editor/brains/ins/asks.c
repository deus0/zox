// what a click on a brain does: each a line of its text, done between two frames (brain_ask)
enum {
    brain_asks_pause,
    brain_asks_go,
    brain_asks_step,
    brain_asks_neuron,
    brain_asks_sense,
    brain_asks_act,
    brain_asks_remove,
    brain_asks_move,        // the window's own: the next right click is its place
};

void button_event_brain_asks(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity brain = window ? zox_getv(window, Target) : 0;
    const entity target = zox_getv(event.clicked, Target);
    if (!zox_alive(brain) || !zox_alive(target)) {
        return;
    }
    const int number = brain_view_number(world, target);
    char line[64] = "";
    switch (zox_getv(event.clicked, BrainAsks)) {
        case brain_asks_pause: snprintf(line, sizeof(line), "pause"); break;
        case brain_asks_go: snprintf(line, sizeof(line), "go"); break;
        case brain_asks_step: snprintf(line, sizeof(line), "step 1"); break;
        case brain_asks_neuron: snprintf(line, sizeof(line), "neuron %i tanh", zox_get(brain, BrainNumbers)->length); break;
        case brain_asks_sense: snprintf(line, sizeof(line), "neuron %i sense 0", zox_get(brain, BrainNumbers)->length); break;
        case brain_asks_act: snprintf(line, sizeof(line), "act %i", number); break;
        case brain_asks_remove: snprintf(line, sizeof(line), "remove %i", number); break;
        default: zox_set_link(world, window, NodegraphMoveLink, target);
    }
    if (line[0]) {
        brain_ask(world, brain, line);
    }
    nodegraph_window_refresh(world, window);
}

// one's output then another's input: that hears it from now, or if it did not any more
void button_event_brain_socket(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity e = zox_get_link(world, event.clicked, NodegraphSocketLink);
    const entity source = window ? zox_get_link(world, window, NodegraphSourceLink) : 0;
    if (!window || !zox_alive(e)) {
        return;
    }
    if (zox_has(event.clicked, NodegraphExecOutput)) {
        zox_set_link(world, window, NodegraphSourceLink, source == e ? 0 : e);
    } else if (zox_alive(source)) {
        char line[64];
        const byte heard = brain_wire_heard(world, e, source).links > 0;
        snprintf(line, sizeof(line), "%s %i %i%s", heard ? "cut" : "hear", brain_view_number(world, e), brain_view_number(world, source),
            heard ? "" : " 0.5");
        brain_ask(world, zox_getv(window, Target), line);
        zox_unlink(world, window, NodegraphSourceLink, source);
    }
    nodegraph_window_refresh(world, window);
}

// Enter in a field
void brain_field_submit(ecs* world, entity window, entity field, const char* text) {
    char line[256];
    const entity target = zox_getv(field, Target);
    if (zox_alive(target) && brain_field_line_of(world, target, zox_getv(field, BrainField), text, line, sizeof(line))) {
        brain_ask(world, zox_getv(window, Target), line);
    }
    nodegraph_window_refresh(world, window);
}

// a right click: on a neuron what's done to it, else what can be added
void brain_view_menu(ecs* world, entity list, entity brain, entity under, int2 at, byte up) {
    const struct { const char* label; byte asks; } on_neuron[] = { { "act by it", brain_asks_act }, { "move it", brain_asks_move },
        { "remove it", brain_asks_remove } }, on_view[] = { { "+ neuron", brain_asks_neuron }, { "+ sense", brain_asks_sense } };
    const int count = under ? 3 : 2;
    for (int i = 0; i < count; i++) {
        const entity item = spawn_nodegraph_menu_item(world, list, under ? on_neuron[i].label : on_view[i].label, at, i, up, 0,
            under ? under : brain);
        zox_setv(item, BrainAsks, under ? on_neuron[i].asks : on_view[i].asks);
        zox_setv(item, ClickEvent, &button_event_brain_asks);
    }
}
