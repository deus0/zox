typedef struct {
    int columns, rows, bands, below, wire_space;
    int2 stride, panel, pin, variables, result;
    int left, right, start;             // the variables', the result's and Start's x
} NodegraphViewLayout;

// a pin's place, for the wires to it
typedef struct {
    entity e;
    int2 position;
} NodegraphViewPlace;

zoxel_dynamic_array(NodegraphViewPlace)

NodegraphViewLayout brain_view_measure(ecs* world, NodegraphViewNode_array_d* nodes);

static int nodegraph_label_width(const char* label, int font) {
    return calculate_zext_size((const byte*) label, strlen(label), font, (byte2) { 4, 2 }, default_line_padding).x + 12;
}

typedef struct { int count, caption, value; } NodegraphPropertyMeasure;

static void nodegraph_measure_property(entity component, const char* label, const char* value, byte toggle, void* context) {
    (void) component;
    NodegraphPropertyMeasure* measure = context;
    measure->count++;
    const int label_width = nodegraph_label_width(label, nodegraph_pin_font);
    const int value_width = nodegraph_label_width(toggle ? "Off" : value, nodegraph_pin_font);
    measure->caption = int_max(measure->caption, label_width);
    measure->value = int_max(measure->value, value_width);
}

static byte nodegraph_snapshot_visible(const TextureData* pixels) {
    for (size_t i = 0; pixels && i < pixels->length; i++) {
        if (pixels->value[i].a) {
            return 1;
        }
    }
    return 0;
}

// a step's picture: a small one (a model's) is drawn larger, a build's as large as it is
static int nodegraph_step_size(ecs* world, entity icon) {
    return int_max(nodegraph_view_icon, zox_getv(icon, TextureSize).x);
}

// how far a node's step reaches under its card's rows in a window, 0 if it drew none; a picture has its room for each
static int nodegraph_step_room(ecs* world, entity window, entity node, int preview_room) {
    if (!window) {
        return preview_room ? preview_room + 16 : 0;
    }
    if (nodegraph_pictured(world, node)) {
        return nodegraph_result_icon + 16;
    }
    const entity preview = zox_has(window, NodegraphStepsHidden) ? 0 : zox_get_link(world, window, NodegraphPreviewLink);
    const entity snapshot = preview ? find_node_snapshot(world, preview, node) : 0;
    if (!snapshot || zox_has(snapshot, SoundData)) {
        return snapshot ? nodegraph_wave_size.y + 12 : 0;
    }
    const entity icon = zox_get_link(world, snapshot, TextureLink);
    return nodegraph_snapshot_visible(icon ? zox_get(icon, TextureData) : NULL) ? nodegraph_step_size(world, icon) + 16 : 0;
}

#define nodegraph_spread_least ((int2) { 40, 12 })  // closer than this cards are spread, room for their wires
#define nodegraph_spread_gap ((int2) { 64, 32 })    // to this

// of nodes put where they are, an output that wasn't goes right of them, level with what it's after: how many did
static size_t nodegraph_place_outputs(ecs* world, NodegraphViewNode_array_d* nodes, int wire_space) {
    size_t count = 0;
    for (size_t i = 0; i < nodes->size; i++) {
        NodegraphViewNode* node = &nodes->data[i];
        const size_t before = nodegraph_view_index(nodes, zox_get_parent(world, node->node));
        if (!nodegraph_terminal(world, node->node) || zox_has(node->node, NodegraphPlace) || before >= nodes->size) {
            continue;
        }
        int right = INT_MIN;
        for (size_t j = 0; j < nodes->size; j++) {
            right = j == i ? right : int_max(right, nodes->data[j].at.x + nodes->data[j].width / 2);
        }
        node->at = (int2) { right + 50 + wire_space + node->width / 2, nodes->data[before].at.y };
        count++;
    }
    return count;
}

static int nodegraph_card_above() {
    return nodegraph_title_offset + nodegraph_view_panel.y / 2;
}

// cards drawn apart: one over another, or too close for a wire between, goes right or down of it, whichever's less. From the left, so
//  they keep their order. Only how they're drawn, the places they were put at (NodegraphPlace) stay
static void nodegraph_spread(NodegraphViewNode_array_d* nodes) {
    const int2 least = nodegraph_spread_least, gap = nodegraph_spread_gap;
    const int above = nodegraph_card_above();
    size_t* order = malloc(sizeof(size_t) * int_max(1, nodes->size));
    for (size_t i = 0; i < nodes->size; i++) {
        size_t to = i;
        for (; to > 0; to--) {
            const int2 a = nodes->data[order[to - 1]].at, b = nodes->data[i].at;
            if (a.x < b.x || (a.x == b.x && a.y >= b.y)) {
                break;
            }
            order[to] = order[to - 1];
        }
        order[to] = i;
    }
    for (size_t i = 1; i < nodes->size; i++) {
        NodegraphViewNode* node = &nodes->data[order[i]];
        for (size_t j = 0; j < i; j++) {
            const NodegraphViewNode other = nodes->data[order[j]];
            const int wide = (node->width + other.width) / 2;
            if (abs(node->at.x - other.at.x) >= wide + least.x || node->at.y + above <= other.at.y - other.below - least.y ||
                node->at.y - node->below >= other.at.y + above + least.y) {
                continue;
            }
            const int right = other.at.x + wide + gap.x, down = other.at.y - other.below - gap.y - above;
            if (right - node->at.x <= node->at.y - down) {
                node->at.x = right;
            } else {
                node->at.y = down;
            }
            j = (size_t) -1;    // against them all again: it only ever goes right and down, so this ends
        }
    }
    free(order);
}

static int2 nodegraph_node_position(ecs* world, NodegraphViewLayout layout, NodegraphViewNode node);

static NodegraphViewLayout nodegraph_view_measure(ecs* world, NodegraphViewNode_array_d* nodes,
    const entity_array_d* variables, int preview_room, entity window)
{
    if (nodes->size && brain_view_part(world, nodes->data[0].node)) {
        return brain_view_measure(world, nodes);
    }
    NodegraphViewLayout layout = { .panel = nodegraph_view_panel, .pin = nodegraph_view_pin, .variables = nodegraph_view_panel };
    int rows = 0;
    char label[256];
    for (size_t i = 0; i < nodes->size; i++) {
        NodegraphViewNode* node = &nodes->data[i];
        layout.columns = int_max(layout.columns, node->column + 1);
        layout.rows = int_max(layout.rows, node->row + 1);
        nodegraph_step_label(world, node->node, label, sizeof(label));
        node->width = int_max(nodegraph_view_panel.x, nodegraph_label_width(label, nodegraph_view_font));
        NodegraphPropertyMeasure measure = { 0 };
        model_nodegraph_property_rows(world, node->node, nodegraph_measure_property, &measure);
        node->properties_open = !window || !ecs_has_pair(world, window, zox_id(NodegraphCollapsedLink), node->node);
        if (measure.count) {
            node->width = int_max(node->width, nodegraph_label_width("Properties +", nodegraph_pin_font));
            if (node->properties_open) {
                node->width = int_max(node->width, measure.caption + measure.value + 28);
            }
        }
        if (find_node_pin(world, node->node, zox_id(NodeOutput), zox_id(PinSound)) || zox_has(node->node, SoundOutputNode)) {
            node->width = int_max(node->width, nodegraph_wave_size.x + 28);     // its wave
        }
        if (window && nodegraph_pictured(world, node->node)) {
            node->width = int_max(node->width, nodegraph_result_icon + 28);
        }
        const entity step = window ? find_node_snapshot(world, zox_get_link(world, window, NodegraphPreviewLink), node->node) : 0;
        const entity icon = step ? zox_get_link(world, step, TextureLink) : 0;
        if (icon) {
            node->width = int_max(node->width, nodegraph_step_size(world, icon) + 36);
        }
        int pins = 0;
        for (int side = 0; side < 2; side++) {
            entity_array_d* children = zox_children_collect(world, node->node, side ? zox_id(NodeOutput) : zox_id(NodeInput));
            node->pin_width[side] = 0;
            pins = int_max(pins, children->size);
            for (size_t p = 0; p < children->size; p++) {
                const entity pin = children->data[p];
                const NodegraphPinInfo info = nodegraph_pin_info(world, pin);
                int width;
                if (info.editable) {
                    nodegraph_pin_caption(world, pin, info, label, sizeof(label));
                    width = nodegraph_label_width(label, nodegraph_pin_font) + 4;
                    nodegraph_variable_value(world, pin, label, sizeof(label));
                    int value_width = nodegraph_label_width(label, nodegraph_pin_font);
                    byte count;
                    const char* const* options = nodegraph_value_options(world, pin, &count);
                    for (byte i = 0; i < count; i++) {
                        value_width = int_max(value_width, nodegraph_label_width(options[i], nodegraph_pin_font) + 20);
                    }
                    width += value_width;
                } else if (nodegraph_pin_variable(world, pin, info)) {
                    nodegraph_pin_caption(world, pin, info, label, sizeof(label));
                    width = nodegraph_label_width(label, nodegraph_pin_font) + 4;
                    get_editor_entity_label(world, info.source, label, sizeof(label));
                    width += nodegraph_label_width(label, nodegraph_pin_font) + 8;
                } else {
                    nodegraph_pin_label(world, pin, info, label, sizeof(label));
                    width = nodegraph_label_width(label, nodegraph_pin_font);
                }
                node->pin_width[side] = int_max(node->pin_width[side], width);
                if (!side && info.source && !nodegraph_pin_variable(world, pin, info)) {
                    layout.wire_space = int_min(layout.wire_space + 3, nodegraph_route_tries * nodegraph_route_gap);
                }
            }
            dispose_entity_array_d(children);
        }
        node->width = int_max(node->width, node->pin_width[0] + node->pin_width[1] + 32);
        layout.panel.x = int_max(layout.panel.x, node->width);
        const int node_rows = pins + (node->properties_open ? measure.count : 0) + (measure.count > 0);
        node->below = node_rows * nodegraph_pin_step + nodegraph_pin_step / 2 +
            nodegraph_step_room(world, window, node->node, preview_room);
        rows = int_max(rows, node_rows);
    }
    for (size_t i = 0; i < variables->size; i++) {
        nodegraph_variable_label(world, variables->data[i], label, sizeof(label));
        layout.variables.x = int_max(layout.variables.x, nodegraph_label_width(label, nodegraph_view_font));
    }
    layout.columns = int_max(1, layout.columns);
    layout.rows = int_max(1, layout.rows);
    layout.bands = (layout.columns + nodegraph_view_wrap - 1) / nodegraph_view_wrap;
    layout.below = layout.pin.y / 2 + rows * nodegraph_pin_step + preview_room + 20;
    layout.stride = (int2) { layout.panel.x + 56 + 2 * layout.wire_space,
        layout.below + nodegraph_title_offset + layout.panel.y / 2 + 56 + layout.wire_space };
    const int edge = (int_min(layout.columns, nodegraph_view_wrap) - 1) * layout.stride.x / 2;
    const int clearance = layout.panel.x / 2 + 50 + layout.wire_space;
    layout.start = -edge - clearance - nodegraph_view_panel.x / 2;
    layout.result = (int2) { int_max(nodegraph_label_width("output", nodegraph_view_font), nodegraph_result_icon + 24),
        layout.panel.y };
    layout.right = edge + clearance + layout.result.x / 2;
    size_t placed = 0;
    for (size_t i = 0; i < nodes->size; i++) {
        nodes->data[i].at = nodegraph_node_position(world, layout, nodes->data[i]);
        placed += zox_has(nodes->data[i].node, NodegraphPlace) != 0;
    }
    if (placed) {
        placed += nodegraph_place_outputs(world, nodes, layout.wire_space);
        nodegraph_spread(nodes);
    }
    if (placed && placed == nodes->size) {  // none where the columns are: Start and the result beside those there are
        layout.start = INT_MAX;
        layout.right = INT_MIN;
    }
    for (size_t i = 0; placed && i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        layout.start = int_min(layout.start, node.at.x - node.width / 2 - 50 - layout.wire_space - nodegraph_view_panel.x / 2);
        layout.right = int_max(layout.right, node.at.x + node.width / 2 + 50 + layout.wire_space + layout.result.x / 2);
    }
    layout.left = layout.start - nodegraph_view_panel.x / 2 - 60 - layout.variables.x / 2;
    return layout;
}

// its first row's y
static int nodegraph_layout_top(NodegraphViewLayout layout) {
    return (layout.bands - 1) * layout.rows * layout.stride.y / 2;
}

static int2 nodegraph_layout_place(NodegraphViewLayout layout, NodegraphViewNode node) {
    const int column = node.column % nodegraph_view_wrap;
    const int band = node.column / nodegraph_view_wrap;
    return (int2) {
        column * layout.stride.x - (int_min(layout.columns, nodegraph_view_wrap) - 1) * layout.stride.x / 2,
        nodegraph_layout_top(layout) - (band * layout.rows + node.row) * layout.stride.y - node.lift
    };
}

static int2 nodegraph_pin_socket(NodegraphViewNode node, int2 center, byte output, int row) {
    return (int2) { center.x + (output ? 1 : -1) * (node.width / 2), center.y - nodegraph_pin_step * (row + 1) };
}

static int2 nodegraph_node_position(ecs* world, NodegraphViewLayout layout, NodegraphViewNode node) {
    return zox_has(node.node, NodegraphPlace) ? zox_getv(node.node, NodegraphPlace) : nodegraph_layout_place(layout, node);
}

static int2 nodegraph_view_capture_size(ecs* world, entity graph, int preview_room) {
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, graph);
    nodegraph_view_collect_loose(world, graph, nodes);
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    const NodegraphViewLayout layout = nodegraph_view_measure(world, nodes, variables, preview_room, 0);
    char title[80];
    get_editor_entity_label(world, graph, title, sizeof(title));
    const int top = nodegraph_layout_top(layout);
    const int high = top + 146;
    const int low = -int_max(top + (layout.rows - 1) * layout.stride.y +
        int_max(layout.below + 40 + layout.wire_space, nodegraph_result_icon + 52),
        ((int) variables->size + 1) * nodegraph_variable_step - top);
    int2 size = {
        int_max(layout.right - layout.left + layout.variables.x / 2 + layout.result.x / 2 + 80,
            nodegraph_label_width(title, 18) + 440),
        high - low + 110
    };
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        size.x = int_max(size.x, 2 * abs(node.at.x) + node.width + 96);
        size.y = int_max(size.y, 2 * (abs(node.at.y) + 64) + (node.at.y < 0 ? 2 * layout.below : 0));
    }
    entity_array_d* places = zox_children_collect(world, graph, zox_id(VariableReference));
    for (size_t i = 0; i < places->size; i++) {
        const int2 at = zox_getv(places->data[i], NodegraphPlace);
        size.x = int_max(size.x, 2 * (abs(at.x) + 160));
        size.y = int_max(size.y, 2 * (abs(at.y) + 64));
    }
    dispose_entity_array_d(places);
    dispose_entity_array_d(variables);
    dispose_NodegraphViewNode_array_d(nodes);
    return size;
}
