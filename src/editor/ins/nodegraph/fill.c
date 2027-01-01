// Draws a window's graph into its pan view: a part each
typedef struct {
    ecs* world;
    entity list, canvas, root;
    entity source, preview, selected;   // the window's
    entity chosen;                      // the variable wired from or clicked last
    byte layer, steps_shown;
    byte open;                          // in a window to edit it in, not a capture
    size_t linked;                      // nodes reached from the starts: the first of nodes
    NodegraphViewNode_array_d* nodes;
    entity_array_d* variables;
    NodegraphViewPlace_array_d* pins;   // each pin's socket, for the wires
    NodegraphBlock_array_d* blocks;     // what the wires go round
    NodegraphWire_array_d* wires;       // drawn last, once it's all placed
    NodegraphViewLayout layout;
} NodegraphFill;

void brain_view_fill(NodegraphFill* fill, entity window);
void fill_nodegraph_variables(ecs* world, entity window, entity graph, entity chosen);

static byte nodegraph_view_find(const NodegraphViewPlace_array_d* places, entity e, int2* at) {
    for (size_t i = 0; i < places->size; i++) {
        if (places->data[i].e == e) {
            *at = places->data[i].position;
            return 1;
        }
    }
    return 0;
}

static void nodegraph_fill_wire(NodegraphFill* fill, int2 from, int2 to, entity source, entity target, color tint) {
    NodegraphWire_array_d_add(fill->wires, ((NodegraphWire) { from, to, source, target, tint }));
}

static void nodegraph_fill_block(NodegraphFill* fill, int2 at, int2 size) {
    NodegraphBlock_array_d_add(fill->blocks, ((NodegraphBlock) { { at.x - size.x / 2, at.y - size.y / 2 },
        { at.x + size.x / 2, at.y + size.y / 2 } }));
}

static entity nodegraph_fill_surface(NodegraphFill* fill, byte kind, entity of, int2 at, int2 size, entity role, byte corner, byte above) {
    ecs* world = fill->world;
    const lint key = nodegraph_key(kind, of, 0, 0);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, size);
        return kept;
    }
    const entity e = spawn_styled_panel(world, fill->list, at, size, role, corner);
    nodegraph_keyed(world, e, key);
    nodegraph_view_layer(world, fill->list, e, above);
    return e;
}

// a card's surface, wires going round it
static entity nodegraph_fill_card(NodegraphFill* fill, entity of, int2 at, int2 size) {
    nodegraph_fill_block(fill, at, size);
    return nodegraph_fill_surface(fill, nodegraph_kind_card, of, at, size, zox_id(PanelSurface), 6, 2);
}

static color nodegraph_variable_outline(const NodegraphFill* fill, entity variable);

// a node's pins, inputs left and outputs right in rows under its execution sockets; returns the rows
static int nodegraph_fill_pins(NodegraphFill* fill, NodegraphViewNode node, int2 center) {
    ecs* world = fill->world;
    char label[256];
    int rows = 0;
    for (int side = 0; side < 2; side++) {
        entity_array_d* children = zox_children_collect(world, node.node, side ? zox_id(NodeOutput) : zox_id(NodeInput));
        rows = int_max(rows, children->size);
        const int2 size = { node.pin_width[side], fill->layout.pin.y };
        for (size_t p = 0; p < children->size; p++) {
            const entity pin = children->data[p];
            const NodegraphPinInfo info = nodegraph_pin_info(world, pin);
            const int2 at = { center.x + (side ? 1 : -1) * ((node.width - size.x) / 2 - 8),
                center.y - nodegraph_pin_step * ((int) p + 1) };
            const entity variable = nodegraph_pin_variable(world, pin, info);
            if (info.editable || variable) {
                nodegraph_pin_caption(world, pin, info, label, sizeof(label));
                const int caption = nodegraph_label_width(label, nodegraph_pin_font);
                const int left = at.x - size.x / 2;
                const int field = size.x - caption - 4;
                spawn_nodegraph_pin_button(world, fill->list, label, (int2) { left + caption / 2, at.y },
                    (int2) { caption, size.y }, pin, pin == fill->source);
                const int2 field_at = { left + caption + 4 + field / 2, at.y }, field_size = { field, size.y };
                if (variable) {
                    get_editor_entity_label(world, variable, label, sizeof(label));
                    const entity tag = spawn_nodegraph_view_button(world, fill->list, label, field_at, field_size,
                        nodegraph_pin_font, nodegraph_variable_outline(fill, variable), pin, 4);
                    zox_setv(tag, ClickEvent, &button_event_nodegraph_reference);
                    nodegraph_tooltip(world, tag);
                } else {
                    nodegraph_variable_value(world, pin, label, sizeof(label));
                    nodegraph_spawn_pin_value(world, fill->list, fill->canvas, pin, label, field_at, field_size, nodegraph_pin_font);
                }
            } else {
                nodegraph_pin_label(world, pin, info, label, sizeof(label));
                spawn_nodegraph_pin_button(world, fill->list, label, at, size, pin, pin == fill->source);
            }
            const int2 socket = nodegraph_pin_socket(node, center, side, p);
            nodegraph_draggable(world, nodegraph_action_socket(world, fill->list, socket,
                pin == fill->source ? color_white : info.tint, pin, 0, (ClickEvent) { button_event_nodegraph_pin }), 1);
            NodegraphViewPlace_array_d_add(fill->pins, ((NodegraphViewPlace) { pin, socket }));
        }
        dispose_entity_array_d(children);
    }
    return rows;
}

// a panel's image in its sunk well
static entity nodegraph_fill_image(NodegraphFill* fill, entity of, int2 at, int width, int size, entity texture) {
    ecs* world = fill->world;
    nodegraph_fill_surface(fill, nodegraph_kind_well, of, at, (int2) { width, size + 8 }, zox_id(PanelInset), 5, 3);
    const lint key = nodegraph_key(nodegraph_kind_image, of, 0, 0);
    const entity kept = nodegraph_keep(world, key);
    if (kept) {
        nodegraph_keep_place(world, kept, at, int2_single(size));
        nodegraph_keep_pixels(world, kept, zox_getv(texture, TextureSize), zox_get(texture, TextureData));
        return kept;
    }
    const entity image = spawn_image(world, prefab_element, fill->list, fill->canvas, at, int2_single(size), float2_half,
        zox_getv(fill->list, Layer) + 4, 0, texture);
    nodegraph_keyed(world, image, key);
    nodegraph_view_layer(world, fill->list, image, 4);
    return image;
}

// what a graph makes, at a place: says so while that's nothing
static void nodegraph_fill_output(NodegraphFill* fill, entity of, int2 at, int width) {
    ecs* world = fill->world;
    const entity result = fill->preview ? zox_get_link(world, fill->preview, TextureLink) : 0;
    if (nodegraph_snapshot_visible(result ? zox_get(result, TextureData) : NULL)) {
        nodegraph_fill_image(fill, of, at, width, nodegraph_result_icon, result);
        return;
    }
    nodegraph_fill_surface(fill, nodegraph_kind_well, of, at, (int2) { width, nodegraph_result_icon + 8 }, zox_id(PanelInset), 5, 3);
    spawn_nodegraph_role_button(world, fill->list, "empty", at, (int2) { nodegraph_label_width("empty", nodegraph_pin_font), nodegraph_view_pin.y },
        nodegraph_pin_font, zox_alignment_centre, zox_id(PanelCaption), 0);
}

// a node's card: its title, execution sockets, pins, properties and its step's icon
static void nodegraph_fill_node(NodegraphFill* fill, NodegraphViewNode node) {
    ecs* world = fill->world;
    const entity list = fill->list;
    const int2 center = node.at;
    const int width = node.width - 20;
    char label[256];
    nodegraph_step_label(world, node.node, label, sizeof(label));
    nodegraph_draggable(world, spawn_nodegraph_role_button(world, list, label,
        (int2) { center.x, center.y + nodegraph_title_offset }, (int2) { node.width - 4, fill->layout.panel.y },
        nodegraph_view_font, zox_alignment_left,
        nodegraph_terminal(world, node.node) ? zox_id(PanelExit) : zox_id(PanelHeader), node.node), 0);
    nodegraph_exec_socket(world, list, (int2) { center.x - node.width / 2, center.y }, node.node, 0, 0);
    if (!fill->open || !nodegraph_pictured(world, node.node)) {     // nothing's after an output
        nodegraph_exec_socket(world, list, (int2) { center.x + node.width / 2, center.y }, node.node, 1,
            fill->source == node.node);
    }
    const int rows = nodegraph_fill_pins(fill, node, center);
    NodegraphPropertyMeasure measure = { 0 };
    model_nodegraph_property_rows(world, node.node, nodegraph_measure_property, &measure);
    NodegraphPropertyDraw properties = { world, list, node.node,
        { center.x, center.y - (rows + 1) * nodegraph_pin_step }, width, measure.caption };
    if (measure.count) {
        const entity header = spawn_nodegraph_role_button(world, list, node.properties_open ? "Properties -" : "Properties +",
            properties.at, (int2) { width, fill->layout.pin.y }, nodegraph_pin_font, zox_alignment_left,
            zox_id(PanelCaption), node.node);
        zox_setv(header, Target, 0);
        zox_set_link(world, header, NodegraphPropertyLink, node.node);
        zox_setv(header, ClickEvent, &button_event_nodegraph_properties);
        properties.at.y -= nodegraph_pin_step;
        if (node.properties_open) {
            model_nodegraph_property_rows(world, node.node, nodegraph_draw_property, &properties);
        }
    }
    int below = center.y - properties.at.y - nodegraph_pin_step / 2;
    const entity snapshot = fill->steps_shown ? find_node_snapshot(world, fill->preview, node.node) : 0;
    const SoundData* sound = snapshot ? zox_get(snapshot, SoundData) : NULL;
    if (sound) {
        const int2 size = { width, nodegraph_wave_size.y };
        spawn_nodegraph_wave(world, list, node.node, sound, (int2) { center.x, center.y - below - size.y / 2 - 4 }, size);
        below += size.y + 12;
    }
    const entity icon = snapshot ? zox_get_link(world, snapshot, TextureLink) : 0;
    // a step that drew nothing has none
    if (fill->open && nodegraph_pictured(world, node.node)) {
        nodegraph_fill_output(fill, node.node, (int2) { center.x, center.y - below - nodegraph_result_icon / 2 - 8 }, width);
        below += nodegraph_result_icon + 16;
    } else if (nodegraph_snapshot_visible(icon ? zox_get(icon, TextureData) : NULL)) {
        const byte selected = node.node == fill->selected;
        const int least = nodegraph_step_size(world, icon), size = selected ? int_max(least, int_min(2 * least, width - 8)) : least;
        const entity image = nodegraph_fill_image(fill, node.node, (int2) { center.x, center.y - below - size / 2 - 8 }, width, size, icon);
        zox_add(image, NodegraphStepIcon);
        below += size + 16;
    }
    const int upper = nodegraph_title_offset + fill->layout.panel.y / 2;
    const entity card = nodegraph_fill_card(fill, node.node, (int2) { center.x, center.y + (upper - below) / 2 },
        (int2) { node.width, upper + below });
    zox_add(card, NodegraphCard);
    zox_set_link(world, card, NodegraphSocketLink, node.node);
}

// the graph's start button level with the first node it starts at, wired to each
static void nodegraph_fill_start(NodegraphFill* fill) {
    ecs* world = fill->world;
    const entity root = fill->root;
    const int2 at = { fill->layout.start, fill->linked ?
        fill->nodes->data[0].at.y : nodegraph_layout_top(fill->layout) };
    nodegraph_fill_block(fill, at, nodegraph_view_panel);
    const entity button = spawn_nodegraph_role_button(world, fill->list, "Start", at, nodegraph_view_panel,
        nodegraph_view_font, zox_alignment_centre, zox_id(PanelEntry), root);
    zox_setv(button, ClickEvent, &button_event_nodegraph_start);
    const int2 socket = { at.x + nodegraph_view_panel.x / 2, at.y };
    nodegraph_exec_socket(world, fill->list, socket, root, 1, fill->source == root);
    zox_each_link(world, root, NodeLink, next) {
        const size_t i = nodegraph_view_index(fill->nodes, next);
        if (i < fill->linked) {
            const NodegraphViewNode node = fill->nodes->data[i];
            const int2 center = node.at;
            const int2 end = { center.x - node.width / 2, center.y };
            nodegraph_fill_wire(fill, socket, end, root, next, nodegraph_socket_color);
        }
    }
}

// each node's wires to the next ones
static void nodegraph_fill_execution(NodegraphFill* fill) {
    ecs* world = fill->world;
    for (size_t i = 0; i < fill->nodes->size; i++) {
        const NodegraphViewNode node = fill->nodes->data[i];
        const int2 from = node.at;
        zox_each_link(world, node.node, NodeLink, next) {
            const size_t j = nodegraph_view_index(fill->nodes, next);
            if (j < fill->nodes->size) {
                const NodegraphViewNode other = fill->nodes->data[j];
                const int2 to = other.at;
                const color tint = zox_has(next, NodeTrue) ? color_green : zox_has(next, NodeFalse) ? color_red :
                    nodegraph_execution_color;
                nodegraph_fill_wire(fill, (int2) { from.x + node.width / 2, from.y }, (int2) { to.x - other.width / 2, to.y },
                    node.node, next, tint);
            }
        }
    }
}

// a variable's row or tag: the one clicked stands out wherever it's used, the one being wired from before it
static color nodegraph_variable_outline(const NodegraphFill* fill, entity variable) {
    return variable == fill->chosen ? color_white : nodegraph_variable_color;
}

// a place clear of the blocks there: under those it would be over
static int2 nodegraph_clear_place(const NodegraphBlock_array_d* blocks, int2 at, int2 size) {
    const int gap = nodegraph_route_clearance;
    for (size_t i = 0; i < blocks->size; i++) {
        const NodegraphBlock block = blocks->data[i];
        if (at.x - size.x / 2 < block.high.x + gap && at.x + size.x / 2 > block.low.x - gap &&
            at.y - size.y / 2 < block.high.y && at.y + size.y / 2 > block.low.y) {
            at.y = block.low.y - gap - size.y / 2;
            i = (size_t) -1;    // against them all again, it only goes down
        }
    }
    return at;
}

// the variables placed among the nodes, each a name with a pin to wire from
static void nodegraph_fill_references(NodegraphFill* fill) {
    ecs* world = fill->world;
    entity_array_d* places = zox_children_collect(world, fill->root, zox_id(VariableReference));
    char label[80];
    for (size_t i = 0; i < places->size; i++) {
        const entity e = places->data[i];
        const entity variable = zox_get_link(world, e, VariableLink);
        if (!variable || !zox_has(e, NodegraphPlace)) {
            continue;
        }
        get_editor_entity_label(world, variable, label, sizeof(label));
        const int2 size = { nodegraph_label_width(label, nodegraph_view_font) + nodegraph_view_panel.y, nodegraph_view_panel.y };
        const int2 at = nodegraph_clear_place(fill->blocks, zox_getv(e, NodegraphPlace), size);
        const entity name = spawn_nodegraph_view_button(world, fill->list, label, at, size, nodegraph_view_font,
            e == fill->source ? color_white : nodegraph_variable_outline(fill, variable), e, 4);
        zox_setv(name, FrameCorner, size.y / 2);
        zox_setv(name, ClickEvent, &button_event_nodegraph_variable);
        nodegraph_draggable(world, name, 0);
        const int2 socket = { at.x + size.x / 2, at.y };
        nodegraph_draggable(world, nodegraph_action_socket(world, fill->list, socket,
            e == fill->source ? color_white : nodegraph_variable_tint(world, variable), e, 0,
            (ClickEvent) { button_event_nodegraph_variable }), 1);
        nodegraph_fill_block(fill, at, size);
        NodegraphViewPlace_array_d_add(fill->pins, ((NodegraphViewPlace) { e, socket }));
    }
    dispose_entity_array_d(places);
}

// a picture's variables in a list of their own left of Start; a window has them in its panel (ins/variables.c)
static void nodegraph_fill_variables(NodegraphFill* fill) {
    if (!fill->variables->size) {
        return;
    }
    ecs* world = fill->world;
    const int2 size = fill->layout.variables;
    const int top = nodegraph_layout_top(fill->layout) + nodegraph_title_offset;
    spawn_nodegraph_role_button(world, fill->list, "Variables", (int2) { fill->layout.left, top },
        (int2) { size.x + 20, fill->layout.panel.y }, nodegraph_view_font, zox_alignment_left, zox_id(PanelHeader), fill->root);
    char label[256];
    int2 at = { fill->layout.left, top };
    for (size_t i = 0; i < fill->variables->size; i++) {
        const entity variable = fill->variables->data[i];
        nodegraph_variable_label(world, variable, label, sizeof(label));
        at.y -= nodegraph_variable_step;
        const entity panel = spawn_nodegraph_view_button(world, fill->list, label, at, size, nodegraph_view_font,
            nodegraph_variable_outline(fill, variable), variable, 4);
        zox_setv(panel, ClickEvent, &button_event_nodegraph_variable);
        nodegraph_view_socket(world, fill->list, (int2) { at.x + size.x / 2, at.y }, nodegraph_variable_tint(world, variable), variable);
    }
    const int high = top + fill->layout.panel.y / 2, low = at.y - size.y / 2 - 8;
    nodegraph_fill_card(fill, fill->root, (int2) { at.x, (high + low) / 2 }, (int2) { size.x + 24, high - low });
}

// a graph with no output node (a build's): one only drawn, right of it, after its last node
static void nodegraph_fill_result(NodegraphFill* fill) {
    ecs* world = fill->world;
    const NodegraphViewLayout layout = fill->layout;
    const entity result = fill->preview ? zox_get_link(world, fill->preview, TextureLink) : 0;
    const TextureData* pixels = result ? zox_get(result, TextureData) : NULL;
    if (!pixels || !pixels->length || !fill->linked) {
        return;
    }
    // the last step its stack runs, else the furthest column's
    size_t output = 0;
    for (size_t i = 1; i < fill->linked; i++) {
        if (fill->nodes->data[i].column >= fill->nodes->data[output].column) {
            output = i;
        }
    }
    const GraphStack* stack = zox_get(fill->root, GraphStack);
    if (stack && stack->count) {
        const size_t last = nodegraph_view_index(fill->nodes, stack->steps[stack->count - 1].node);
        output = last < fill->linked ? last : output;
    }
    const NodegraphViewNode node = fill->nodes->data[output];
    if (fill->open && nodegraph_pictured(world, node.node)) {
        return;     // it's in that
    }
    const int2 from = node.at;
    const int2 at = { layout.right, from.y };
    const int2 start = { from.x + node.width / 2, from.y };
    const int2 end = { at.x - layout.result.x / 2, at.y };
    nodegraph_fill_wire(fill, start, end, node.node, result, nodegraph_execution_color);
    nodegraph_view_socket(world, fill->list, end, nodegraph_execution_color, fill->root);
    const int body = nodegraph_result_icon + 20;
    nodegraph_fill_card(fill, zox_id(TextureLink), (int2) { at.x, at.y - body / 2 }, (int2) { layout.result.x, layout.result.y + body });
    spawn_nodegraph_role_button(world, fill->list, "output", at, (int2) { layout.result.x - 4, layout.result.y },
        nodegraph_view_font, zox_alignment_left, zox_id(PanelExit), 0);
    nodegraph_fill_output(fill, fill->root, (int2) { at.x, at.y - layout.result.y / 2 - body / 2 }, layout.result.x - 16);
}

// a value's wire to each input that takes a node's output, or a variable from where it's placed
static void nodegraph_fill_wires(NodegraphFill* fill) {
    ecs* world = fill->world;
    for (size_t i = 0; i < fill->pins->size; i++) {
        const NodegraphViewPlace pin = fill->pins->data[i];
        const entity placed = zox_has(pin.e, NodeInput) ? nodegraph_pin_reference(world, pin.e) : 0;
        const entity wired = placed ? placed : zox_has(pin.e, NodeInput) ? zox_get_link(world, pin.e, VariableLink) : 0;
        int2 from;
        if (wired && nodegraph_view_find(fill->pins, wired, &from)) {
            nodegraph_fill_wire(fill, from, pin.position, wired, pin.e, nodegraph_pin_info(world, pin.e).tint);
        }
    }
}

// a capture's title over it: the graph's name and seed
static void nodegraph_fill_title(NodegraphFill* fill, lint seed) {
    ecs* world = fill->world;
    const NodegraphViewLayout layout = fill->layout;
    char name[80], label[256];
    get_editor_entity_label(world, fill->root, name, sizeof(name));
    snprintf(label, sizeof(label), "%s  /  seed %lld", name, (long long) seed);
    const int2 at = { (layout.left + layout.right) / 2,
        nodegraph_layout_top(layout) + 120 };
    spawn_nodegraph_view_button(world, fill->list, label, at, (int2) { nodegraph_label_width(label, 18), 32 }, 18,
        editor_button_outline, fill->root, 4);
}

static void nodegraph_fill_end(NodegraphFill* fill) {
    dispose_NodegraphWire_array_d(fill->wires);
    dispose_NodegraphBlock_array_d(fill->blocks);
    dispose_NodegraphViewPlace_array_d(fill->pins);
    dispose_entity_array_d(fill->variables);
    dispose_NodegraphViewNode_array_d(fill->nodes);
}

// fills the window's pan view with the graph: its nodes and their pins, links, wires and variables, its created nodes
//  not linked yet in a column before the starts. Drawn again what's the same stays (fun/nodegraph_keep.c)
void fill_nodegraph_view(ecs* world, entity list, entity root) {
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    NodegraphFill fill = {
        .world = world, .list = list, .root = root, .canvas = zox_get_parent_by_id(world, list, zox_id(Canvas)),
        .source = window ? zox_get_link(world, window, NodegraphSourceLink) : 0,
        .preview = window ? zox_get_link(world, window, NodegraphPreviewLink) : 0,
        .selected = window ? zox_get_link(world, window, NodegraphSelectedLink) : 0,
        .layer = zox_getv(list, Layer) + 3, .steps_shown = window && !zox_has(window, NodegraphStepsHidden),
        .open = window && !zox_has(window, NodegraphCapture),
        .nodes = nodegraph_view_collect(world, root), .variables = zox_children_collect(world, root, zox_id(NodeVariable)),
        .pins = create_NodegraphViewPlace_array_d(initial_dynamic_array_size),
        .blocks = create_NodegraphBlock_array_d(initial_dynamic_array_size),
        .wires = create_NodegraphWire_array_d(initial_dynamic_array_size),
    };
    fill.chosen = fill.source && !zox_has(fill.source, VariableReference) ? fill.source :
        fill.source ? zox_get_link(world, fill.source, VariableLink) : fill.selected;
    fill.linked = fill.nodes->size;
    nodegraph_view_collect_loose(world, root, fill.nodes);
    const int preview_room = fill.steps_shown && fill.preview ? nodegraph_preview_room(world, root,
        fill.selected && !zox_has(fill.selected, NodeVariable)) : 0;
    fill.layout = nodegraph_view_measure(world, fill.nodes, fill.variables, preview_room, window);
    if (zox_has(root, Brain)) {
        brain_view_fill(&fill, window);
        nodegraph_fill_end(&fill);
        return;
    }
    // a value typed on a card stops being typed as it's drawn again, a variable's doesn't (ins/variables.c)
    if (zox_valid(input_field_focus) && zox_has(input_field_focus, NodegraphValueField) &&
        zox_get_parent(world, input_field_focus) == list) {
        input_field_unfocus(world);
    }
    nodegraph_keep_begin();
    nodegraph_keep_from(world, list, 0);
    if (window && zox_get_link(world, window, ScrollviewLink)) {
        nodegraph_keep_from(world, zox_get_link(world, window, ScrollviewLink), zox_id(NodegraphVariables));
    }
    if (window && zox_has(window, NodegraphCapture)) {
        nodegraph_fill_title(&fill, zox_getv(window, NodegraphPreviewSeed));
    }
    for (size_t i = 0; i < fill.nodes->size; i++) {
        nodegraph_fill_node(&fill, fill.nodes->data[i]);
    }
    if (zox_has(root, NodeGraph)) {
        nodegraph_fill_start(&fill);
    }
    nodegraph_fill_execution(&fill);
    nodegraph_fill_references(&fill);
    if (window && zox_has(window, NodegraphCapture)) {
        nodegraph_fill_variables(&fill);
    } else if (window && zox_has(root, NodeGraph)) {
        fill_nodegraph_variables(world, window, root, fill.chosen);
    }
    nodegraph_fill_result(&fill);
    nodegraph_fill_wires(&fill);
    nodegraph_route_all(world, list, fill.layer, fill.blocks, fill.wires);
    nodegraph_keep_end(world);
    nodegraph_fill_end(&fill);
}
