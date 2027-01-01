static byte nodegraph_entry_chain_valid(ecs* world, entity first) {
    entity nodes[node_stack_max];
    int count = 0;
    for (entity node = first; node; node = zox_get_link(world, node, NodeLink)) {
        if (count == node_stack_max || !zox_valid(node) || !zox_has(node, Node) ||
            zox_get_links_count(world, node, NodeLink) > 1) {
            return 0;
        }
        for (int i = 0; i < count; i++) {
            if (nodes[i] == node) {
                return 0;
            }
        }
        entity_array_d* inputs = zox_children_collect(world, node, zox_id(NodeInput));
        byte valid = 1;
        for (size_t i = 0; i < inputs->size && valid; i++) {
            const entity source = zox_get_link(world, inputs->data[i], VariableLink);
            if (source && zox_has(source, NodeOutput)) {
                const entity owner = zox_get_parent(world, source);
                int j = 0;
                while (j < count && nodes[j] != owner) {
                    j++;
                }
                valid = j < count;
            }
        }
        dispose_entity_array_d(inputs);
        if (!valid) {
            return 0;
        }
        nodes[count++] = node;
    }
    return 1;
}

static byte nodegraph_change_entry(ecs* world, entity graph, entity node) {
    if (!zox_valid(graph) || !zox_valid(node) || !zox_has(graph, NodeGraph) || !zox_has(node, Node) ||
        get_nodegraph_root(world, node) != graph) {
        return 0;
    }
    const int count = zox_get_links_count(world, graph, NodeLink);
    for (int i = 0; i < count; i++) {
        if (zox_get_link_index(world, graph, NodeLink, i) == node) {
            zox_unlink(world, graph, NodeLink, node);
            node_graph_edited(world, graph);
            return 1;
        }
    }
    const byte stacked = nodegraph_stacked(world, graph);
    if (stacked && !nodegraph_entry_chain_valid(world, node)) {
        return 0;
    }
    const entity parent = zox_get_parent(world, node);
    if (parent != graph) {
        zox_unlink(world, parent, NodeLink, node);
    }
    const entity first = zox_get_link(world, graph, NodeLink);
    if (stacked) {
        zox_unlink_all(world, graph, NodeLink);
    }
    new_link_single_node(world, graph, node);
    // an output Start went straight to still ends it
    if (stacked && first && nodegraph_terminal(world, first)) {
        entity last = node;
        for (entity next = last; next; next = zox_get_link(world, next, NodeLink)) {
            last = next;
        }
        if (!nodegraph_terminal(world, last)) {
            new_link_single_node(world, last, first);
        }
    }
    return 1;
}

static byte nodegraph_change_execution(ecs* world, entity graph, entity from, entity to) {
    if (!zox_valid(from) || !zox_valid(to) || get_nodegraph_root(world, to) != graph ||
        get_nodegraph_root(world, from) != graph || !zox_has(to, Node) || from == to) {
        return 0;
    }
    if (from == graph) {
        return nodegraph_change_entry(world, graph, to);
    }
    if (!zox_has(from, Node) || nodegraph_terminal(world, from)) {
        return 0;
    }
    if (ecs_has_pair(world, from, zox_id(NodeLink), to)) {
        zox_unlink(world, from, NodeLink, to);
        if (zox_get_parent(world, to) == from) {
            zox_set_parent_non_fragment(world, to, graph);
        }
        node_graph_edited(world, graph);
        return 1;
    }
    if (nodegraph_reaches(world, to, from) || zox_get_parent(world, to) != graph ||
        ecs_has_pair(world, graph, zox_id(NodeLink), to)) {
        return 0;
    }
    if (nodegraph_stacked(world, graph)) {
        const int successors = zox_get_links_count(world, from, NodeLink);
        if (successors > 1 || zox_get_links_count(world, to, NodeLink) ||
            (nodegraph_reaches(world, graph, from) && !nodegraph_has_stack_room(world, graph))) {
            return 0;
        }
        entity_array_d* inputs = zox_children_collect(world, to, zox_id(NodeInput));
        byte valid = 1;
        for (size_t i = 0; i < inputs->size && valid; i++) {
            const entity source = zox_get_link(world, inputs->data[i], VariableLink);
            if (source && zox_has(source, NodeOutput)) {
                valid = nodegraph_reaches(world, zox_get_parent(world, source), from);
            }
        }
        dispose_entity_array_d(inputs);
        if (!valid) {
            return 0;
        }
        const entity next = zox_get_link(world, from, NodeLink);
        if (next) {
            zox_unlink(world, from, NodeLink, next);
            new_link_single_node(world, to, next);
        }
    }
    new_link_single_node(world, from, to);
    return 1;
}

static entity nodegraph_value_component(ecs* world, entity e) {
    NodegraphProperty value;
    return nodegraph_value_property(world, e, &value) ? value.component : 0;
}

// does an input take source's type of value: what it holds or what it's wired to says its own
static byte nodegraph_pin_takes(ecs* world, entity graph, entity input, entity source) {
    const entity old = zox_get_link(world, input, VariableLink);
    const entity local_type = nodegraph_value_component(world, input);
    const entity expected_value = local_type || !old ? local_type : nodegraph_value_component(world, old);
    const entity given_value = nodegraph_value_component(world, source);
    const char* expected = nodegraph_pin_info(world, input).type;
    const char* given = nodegraph_pin_info(world, source).type;
    // its kind says what (nodes' node_connects)
    const NodeLineInput* line = nodegraph_pin_line(world, input);
    if (line && line->carries) {
        const entity is = zox_has(source, NodeOutput) ? nodegraph_pin_carries(world, source, zox_get_link(world, source, VariableLink)) : 0;
        return zox_has_id(source, *line->carries) || is == *line->carries ||
            (line->other && (zox_has_id(source, *line->other) || is == *line->other));
    }
    // a sound node's input takes a number or a node's sound
    const byte signal = zox_has(graph, SoundGraph) && (zox_has(source, PinSound) || zox_has(source, FloatValue));
    if (!signal && (expected_value ? expected_value != given_value : expected && (!given || strcmp(expected, given)))) {
        return 0;
    }
    byte options;
    if (nodegraph_value_options(world, input, &options) && zox_has(source, ByteValue) &&
        zox_getv(source, ByteValue) >= options) {
        return 0;
    }
    if (expected && !strcmp(expected, "Shape")) {
        const entity asset = zox_get_link(world, source, ValueLink);
        if (asset && !zox_has_id(asset, zox_has(graph, TextureGraph) ? zox_id(Shape2) : zox_id(Shape3))) {
            return 0;
        }
    }
    return 1;
}

// A data source is either a graph variable, placed on the view or not, or an output that runs before its input.
byte nodegraph_wire(ecs* world, entity input, entity source) {
    if (!zox_valid(input) || !zox_has(input, NodeInput)) {
        return 0;
    }
    const entity reference = source && zox_valid(source) && zox_has(source, VariableReference) ? source : 0;
    if (reference) {
        source = zox_get_link(world, reference, VariableLink);
        if (!source) {
            return 0;
        }
    }
    const entity old = zox_get_link(world, input, VariableLink);
    if (source == old) {
        // the same variable from where it's placed: only what's shown
        if (!reference || reference == nodegraph_pin_reference(world, input)) {
            return 0;
        }
        zox_set_link(world, input, ReferenceLink, reference);
        return 1;
    }
    if (!source) {
        zox_unlink(world, input, VariableLink, old);
        zox_set_link(world, input, ReferenceLink, 0);
        node_graph_edited(world, input);
        return 1;
    }
    const entity node = zox_get_parent(world, input);
    const entity graph = get_nodegraph_root(world, node);
    if (!zox_valid(source) || !graph || (!zox_has(source, NodeOutput) && !zox_has(source, NodeVariable)) ||
        get_nodegraph_root(world, source) != graph || !nodegraph_pin_takes(world, graph, input, source)) {
        return 0;
    }
    const entity from = zox_has(source, NodeOutput) ? zox_get_parent(world, source) : 0;
    if (from == node) {
        return 0;
    }
    if (from && !nodegraph_reaches(world, from, node)) {
        if (!zox_has(graph, NodeGraph) || zox_get_parent(world, from) != graph ||
            nodegraph_reaches(world, graph, from) || !nodegraph_reaches(world, graph, node) ||
            zox_get_links_count(world, from, NodeLink) || !nodegraph_has_stack_room(world, graph)) {
            return 0;
        }
        insert_node_before(world, from, node);
    }
    zox_set_link(world, input, VariableLink, source);
    zox_set_link(world, input, ReferenceLink, reference);
    node_graph_edited(world, node);
    return 1;
}

static byte nodegraph_affects_preview(ecs* world, entity graph, entity target) {
    if (zox_has(target, NodeVariable)) {
        const ZoxName* name = zox_get(target, ZoxName);
        if (name && zox_has(graph, ModelGraph) && !strcmp(name->value, "size")) {
            return 1;
        }
        entity_array_d* inputs = zox_each_collect(world, ecs_pair(zox_id(VariableLink), target));
        byte used = 0;
        for (size_t i = 0; i < inputs->size && !used; i++) {
            used = nodegraph_reaches(world, graph, zox_get_parent(world, inputs->data[i]));
        }
        dispose_entity_array_d(inputs);
        return used;
    }
    const entity node = zox_has(target, Node) ? target : zox_get_parent(world, target);
    return nodegraph_reaches(world, graph, node);
}

// What the view's menus, its variables' panel and /graph (eve/graph_command.c) make and delete

// a variable of a type (nodegraph_variable_types' kind), called name or the next "variable n"; 0 if it's full or has one so called
entity nodegraph_add_variable(ecs* world, entity graph, byte kind, const char* name) {
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    uint number = variables->size;
    dispose_entity_array_d(variables);
    if (number >= node_stack_variables || (name && find_node_variable(world, graph, name))) {
        return 0;
    }
    char next[32];
    while (!name) {
        snprintf(next, sizeof(next), "variable %u", ++number);
        name = find_node_variable(world, graph, next) ? NULL : next;
    }
    const entity variable = spawn_node_variable(world, graph, name);
    if (kind == nodegraph_menu_byte) {
        zox_setv(variable, ByteValue, 0);
    } else if (kind == nodegraph_menu_int) {
        zox_setv(variable, IntValue, 0);
    } else if (kind == nodegraph_menu_float) {
        zox_setv(variable, FloatValue, 0);
    } else if (kind == nodegraph_menu_float3) {
        zox_setv(variable, Float3Value, float3_zero);
    } else if (kind == nodegraph_menu_range) {
        zox_setv(variable, Float2Value, ((float2) { 0, 1 }));
    } else if (kind == nodegraph_menu_color) {
        zox_setv(variable, ColorValue, color_white);
    } else {
        zox_setv(variable, Byte3Value, byte3_single(8));
    }
    node_graph_edited(world, graph);
    return variable;
}

// another name for a variable, one line and no other variable's; its pins stay on it
byte nodegraph_rename_variable(ecs* world, entity variable, const char* name) {
    const entity graph = zox_get_parent(world, variable);
    if (!name[0] || strlen(name) >= 64 || strpbrk(name, "\r\n") || find_node_variable(world, graph, name)) {
        return 0;
    }
    set_ZoxName(world, variable, name);
    node_graph_edited(world, graph);
    return 1;
}

// a registered kind's node (node_kinds' place), not linked yet unless it's the graph's first; 0 if the graph takes none
entity nodegraph_add_node(ecs* world, entity graph, byte kind, const int2* at) {
    if (kind >= node_kinds_count || (node_kinds[kind].graph_type && !zox_has_id(graph, node_kinds[kind].graph_type))) {
        return 0;
    }
    const entity node = node_kinds[kind].spawn(world);
    zox_set_parent_non_fragment(world, node, graph);
    if (!zox_get_link(world, graph, NodeLink)) {
        new_link_single_node(world, graph, node);
    }
    if (at) {
        zox_setv(node, NodegraphPlace, *at);
    }
    return node;
}

// a variable placed among the nodes, to wire from there
entity nodegraph_place_variable(ecs* world, entity graph, entity variable, int2 at) {
    const entity e = zox_new();
    zox_add(e, VariableReference);
    zox_setv(e, NodegraphPlace, at);
    zox_link(world, e, VariableLink, variable);
    zox_set_parent_non_fragment(world, e, graph);
    return e;
}

// a node, a variable with the places it has, or one of those places (its pins then name it again)
void nodegraph_remove(ecs* world, entity graph, entity victim) {
    if (zox_has(victim, Node)) {
        remove_node(world, victim);
    } else if (zox_has(victim, VariableReference)) {
        zox_delete(victim);
    } else if (zox_has(victim, NodeVariable)) {
        node_graph_edited(world, victim);
        entity_array_d* places = zox_children_collect(world, graph, zox_id(VariableReference));
        for (size_t i = 0; i < places->size; i++) {
            if (zox_get_link(world, places->data[i], VariableLink) == victim) {
                zox_delete(places->data[i]);
            }
        }
        dispose_entity_array_d(places);
        zox_delete(victim);
    }
}
