// let go after a drag, it isn't clicked (eve/nodegraph_drag.c)
static byte nodegraph_was_dragged(ecs* world, entity window, entity e) {
    return window && zox_get_link(world, window, NodegraphDragLink) == e;
}

static void button_event_nodegraph_start(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    if (window) {
        const entity graph = zox_getv(window, Target);
        const entity selected = zox_get_link(world, window, NodegraphSourceLink);
        zox_set_link(world, window, NodegraphSourceLink, selected == graph ? 0 : graph);
        nodegraph_window_refresh(world, window);
    }
}

// a node clicked: inspected, and selected (its step drawn bigger)
void button_event_nodegraph_node(ecs* world, ClickEventData event) {
    if (!zox_has(event.clicked, Target)) {
        return;
    }
    const entity node = zox_getv(event.clicked, Target);
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity graph = window ? zox_getv(window, Target) : 0;
    if (nodegraph_was_dragged(world, window, event.clicked)) {
        return;
    }
    if (graph && zox_get_link(world, window, NodegraphSourceLink) == graph && zox_has(node, Node)) {
        if (nodegraph_change_entry(world, graph, node)) {
            zox_unlink(world, window, NodegraphSourceLink, graph);
            nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
            nodegraph_window_refresh(world, window);
        }
        return;
    }
    inspector_select_target(world, event.clicker, node);
    if (window && (zox_has(node, Node) || brain_view_part(world, node))) {
        zox_set_link(world, window, NodegraphSelectedLink, node);
        nodegraph_window_refresh(world, window);
    }
}

static void button_event_nodegraph_execution(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity node = zox_get_link(world, event.clicked, NodegraphSocketLink);
    if (!window || !zox_valid(node) || nodegraph_was_dragged(world, window, event.clicked)) {
        return;
    }
    const entity source = zox_get_link(world, window, NodegraphSourceLink);
    if (zox_has(event.clicked, NodegraphExecOutput)) {
        zox_set_link(world, window, NodegraphSourceLink, source == node ? 0 : node);
    } else {
        const entity graph = zox_getv(window, Target);
        if (!nodegraph_change_execution(world, graph, source, node)) {
            return;
        }
        zox_unlink(world, window, NodegraphSourceLink, source);
        nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
    }
    nodegraph_window_refresh(world, window);
}

static void nodegraph_commit_value(ecs* world, entity window, entity target, entity property, const char* text) {
    if (!zox_valid(window) || !zox_valid(target)) {
        return;
    }
    if (property) {
        if (model_nodegraph_edit_property(world, target, property, text) != 2) {
            return;
        }
        node_graph_edited(world, target);
    } else {
        if (!nodegraph_set_value(world, target, text)) {
            return;
        }
    }
    const entity graph = zox_getv(window, Target);
    if (nodegraph_affects_preview(world, graph, target)) {
        nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
    }
    nodegraph_window_refresh(world, window);
}

static void button_event_nodegraph_enum(ecs* world, ClickEventData event) {
    const entity dropdown = zox_get_parent(world, zox_get_parent(world, event.clicked));
    const entity window = zox_get_parent_by_id(world, dropdown, zox_id(NodegraphUI));
    char value[16];
    snprintf(value, sizeof(value), "%u", zox_getv(event.clicked, ChildIndex));
    item_list_close(world, dropdown);
    nodegraph_commit_value(world, window, zox_getv(dropdown, Target), 0, value);
}

static void button_event_nodegraph_property_toggle(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity node = zox_getv(event.clicked, Target);
    const entity property = zox_get_link(world, event.clicked, NodegraphPropertyLink);
    const byte* value = property && zox_valid(node) ? zox_get_id(node, property) : NULL;
    if (value) {
        nodegraph_commit_value(world, window, node, property, *value ? "0" : "1");
    }
}

static void button_event_nodegraph_properties(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity node = zox_get_link(world, event.clicked, NodegraphPropertyLink);
    if (window && node) {
        if (ecs_has_pair(world, window, zox_id(NodegraphCollapsedLink), node)) {
            zox_unlink(world, window, NodegraphCollapsedLink, node);
        } else {
            zox_link(world, window, NodegraphCollapsedLink, node);
        }
        nodegraph_window_refresh(world, window);
    }
}

// an input wired in a window, as it's clicked or a wire's dropped on it: 0 if it doesn't take it
byte nodegraph_window_wire(ecs* world, entity window, entity input, entity source) {
    if (!nodegraph_wire(world, input, source)) {
        return 0;
    }
    zox_set_link(world, window, NodegraphSourceLink, 0);
    const entity graph = zox_getv(window, Target);
    if (nodegraph_affects_preview(world, graph, input)) {
        nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
    }
    return 1;
}

// a pin clicked: an input wires to the window's chosen source, an output becomes the source
void button_event_nodegraph_pin(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity socket = zox_get_link(world, event.clicked, NodegraphSocketLink);
    const entity pin = socket ? socket : zox_getv(event.clicked, Target);
    if (!window || !zox_valid(pin) || nodegraph_was_dragged(world, window, event.clicked)) {
        return;
    }
    const entity source = zox_get_link(world, window, NodegraphSourceLink);
    if (zox_has(pin, NodeInput)) {
        // with nothing to wire it's only pressed, a drag from it starts
        if (!zox_valid(source) || !nodegraph_window_wire(world, window, pin, source)) {
            return;
        }
    } else if (zox_has(pin, NodeOutput)) {
        zox_set_link(world, window, NodegraphSourceLink, pin);
    }
    nodegraph_window_refresh(world, window);
}

// a variable clicked, or where it's placed: inspected, and the source for the next input clicked
void button_event_nodegraph_variable(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity socket = zox_get_link(world, event.clicked, NodegraphSocketLink);
    const entity source = socket ? socket : zox_getv(event.clicked, Target);
    if (!zox_valid(source) || nodegraph_was_dragged(world, window, event.clicked)) {
        return;
    }
    inspector_select_target(world, event.clicker, zox_has(source, VariableReference) ?
        zox_get_link(world, source, VariableLink) : source);
    if (window) {
        zox_set_link(world, window, NodegraphSourceLink, source);
        nodegraph_window_refresh(world, window);
    }
}

// a variable's tag on a pin clicked: inspected, and it lit up wherever it's used. It never wires, the pin's name does
static void button_event_nodegraph_reference(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity pin = zox_getv(event.clicked, Target);
    const entity variable = zox_valid(pin) ? zox_get_link(world, pin, VariableLink) : 0;
    if (window && variable) {
        inspector_select_target(world, event.clicker, variable);
        zox_set_link(world, window, NodegraphSelectedLink, variable);
        nodegraph_window_refresh(world, window);
    }
}

// Enter commits a typed pin, variable, or property value.
void nodegraph_value_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity field = it->entities[i];
        zox_remove(field, TextInputSubmitted);
        const entity window = zox_get_parent_by_id(world, field, zox_id(NodegraphUI));
        char* text = input_field_value(world, field);
        if (zox_has(field, BrainField)) {
            brain_field_submit(world, window, field, text);
        } else {
            const entity target = zox_getv(field, Target);
            if (!zox_has(field, NodegraphVariableName)) {
                nodegraph_commit_value(world, window, target, zox_get_link(world, field, NodegraphPropertyLink), text);
                if (zox_valid(target) && zox_has(target, NodeVariable) && field == input_field_focus) {
                    input_field_unfocus(world);     // done: kept as it's drawn again otherwise (ins/variables.c)
                }
            } else if (window && nodegraph_rename_variable(world, target, text)) {
                input_field_unfocus(world);
                nodegraph_window_refresh(world, window);
            }
        }
        free(text);
    }
}
