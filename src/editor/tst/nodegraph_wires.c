// tst: nodegraph_routes, the ways wires go (no window): bare blocks and wires
//  - a card between two sockets is gone round, and so is the target's own when it was moved behind its source
//  - wires of two sources between the same two cards don't lie on each other; two of one source share their way
static int zox_tst_nodegraph_route_cost(const NodegraphBlock_array_d* blocks, const NodegraphWire_array_d* laid,
    NodegraphWire wire, int2* points)
{
    nodegraph_route(blocks, laid, wire, points);
    zox_tst_check(int2_equals(points[0], wire.from) && int2_equals(points[nodegraph_route_points - 1], wire.to),
        "a wire doesn't reach both its sockets");
    int cost = 0;
    for (int i = 1; i < nodegraph_route_points; i++) {
        zox_tst_check(points[i - 1].x == points[i].x || points[i - 1].y == points[i].y, "a wire goes at a slant");
        wire.from = points[i - 1];
        wire.to = points[i];
        cost += nodegraph_segment_cost(blocks, laid, wire);
    }
    return cost;
}

static void zox_tst_nodegraph_route_lay(NodegraphWire_array_d* laid, NodegraphWire wire, const int2* points) {
    for (int i = 1; i < nodegraph_route_points; i++) {
        wire.from = points[i - 1];
        wire.to = points[i];
        NodegraphWire_array_d_add(laid, wire);
    }
}

static void zox_tst_nodegraph_routes_check(ecs* world) {
    (void) world;
    NodegraphBlock_array_d* blocks = create_NodegraphBlock_array_d(initial_dynamic_array_size);
    NodegraphWire_array_d* laid = create_NodegraphWire_array_d(initial_dynamic_array_size);
    NodegraphBlock_array_d_add(blocks, ((NodegraphBlock) { { -100, -100 }, { 0, 20 } }));
    NodegraphBlock_array_d_add(blocks, ((NodegraphBlock) { { 200, -100 }, { 300, 20 } }));
    NodegraphBlock_array_d_add(blocks, ((NodegraphBlock) { { 500, -100 }, { 600, 20 } }));
    int2 points[nodegraph_route_points];
    const NodegraphWire across = { { 0, 0 }, { 500, 0 }, 1, 2, color_white };
    zox_tst_check(zox_tst_nodegraph_route_cost(blocks, laid, across, points) < nodegraph_route_blocked,
        "a wire goes through the card between");
    const NodegraphWire back = { { 600, 0 }, { -100, 0 }, 3, 4, color_white };
    zox_tst_check(zox_tst_nodegraph_route_cost(blocks, laid, back, points) < nodegraph_route_blocked,
        "a wire back to a card behind goes through one");
    const NodegraphWire first = { { 0, -30 }, { 200, -60 }, 5, 6, color_white };
    zox_tst_nodegraph_route_cost(blocks, laid, first, points);
    zox_tst_nodegraph_route_lay(laid, first, points);
    const NodegraphWire second = { { 0, -50 }, { 200, -80 }, 7, 8, color_white };
    zox_tst_check(zox_tst_nodegraph_route_cost(blocks, laid, second, points) < nodegraph_route_overlap,
        "the wires of two sources lie on each other");
    const NodegraphWire branch = { first.from, { 200, -80 }, first.source, 9, color_white };
    zox_tst_check(zox_tst_nodegraph_route_cost(blocks, laid, branch, points) < 200 + 50,
        "a source's second wire doesn't share the first's way");
    dispose_NodegraphWire_array_d(laid);
    dispose_NodegraphBlock_array_d(blocks);
}

// tst: nodegraph_references, a graph's variables named on the pins they're used by, with no wires to their list
//  - a graph of two nodes: both read the variable "box", the first writes "made". Two wires only, Start's and the nodes'
//  - no mouse, its panels clicked by their event (on_element_clicked), each step once the view is redrawn
//  - a tag clicked: its variable selected, the pin's link as it was even with another variable chosen to wire
//  - its menu (nodegraph_view_menu, as a right click does): "Disconnect", clicked: that pin free, the other still on box
//  - saves tst/nodegraph_references.bmp to look at
static entity zox_tst_nodegraph_references_graph;

// a pin's tag in the view, 0 if it has none
static entity zox_tst_nodegraph_reference(ecs* world, entity list, entity pin) {
    entity children[nodegraph_view_max * 2];
    const uint count = zox_get_children(world, list, children, nodegraph_view_max * 2);
    for (uint i = 0; i < count; i++) {
        if (zox_has(children[i], ClickEvent) && zox_getv(children[i], ClickEvent) == &button_event_nodegraph_reference &&
            zox_getv(children[i], Target) == pin) {
            return children[i];
        }
    }
    return 0;
}

static byte zox_tst_nodegraph_references_ready(ecs* world) {
    static entity window, list, box, made, reads[2], writes;
    static int step;
    zox_tst_progress(step);
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    if (step && (!list || zox_getv(window, NodegraphRedraw))) {
        zox_tst_waiting = "the view drawn";
        list = window ? get_editor_window_list(world, window) : 0;
        return 0;
    }
    switch (step) {
        case 0: {
            const entity graph = spawn_nodegraph(world, 0, "tst_references_graph");
            zox_tst_nodegraph_references_graph = graph;
            box = spawn_node_variable(world, graph, "box");
            zox_setv(box, Byte3Value, byte3_single(8));
            made = spawn_node_variable(world, graph, "made");
            entity previous = graph;
            for (int i = 0; i < 2; i++) {
                const entity node = spawn_node_leaf(world, prefab_node);
                set_ZoxName(world, node, i ? "second" : "first");
                new_link_single_node(world, previous, node);
                reads[i] = spawn_node_input(world, node, zox_id(PinSize), box, 0);
                previous = node;
            }
            writes = spawn_node_output(world, zox_get_parent(world, reads[0]), zox_id(PinOut));
            zox_link(world, writes, VariableLink, made);
            window = spawn_nodegraph_window(world, canvas, graph);
            break;
        }
        case 1: {
            zox_tst_waiting = "a tag on each pin of a variable";
            if (!zox_tst_nodegraph_reference(world, list, reads[0]) || !zox_tst_nodegraph_reference(world, list, reads[1]) ||
                !zox_tst_nodegraph_reference(world, list, writes)) {
                return 0;
            }
            int lines = 0;
            iter children = zox_children(world, list);
            while (zox_children_next(children)) {
                for (int i = 0; i < children.count; i++) {
                    lines += zox_has(children.entities[i], LayoutLinePoints);
                }
            }
            zox_tst_check(lines == 2, "[%i] pieces of wire, not Start's and the nodes' 2", lines);
            char label[64];
            nodegraph_pin_caption(world, writes, nodegraph_pin_info(world, writes), label, sizeof(label));
            zox_tst_check(strstr(label, "->") != NULL, "a pin that writes a variable reads [%s]", label);
            zox_set_link(world, window, NodegraphSourceLink, made);
            on_element_clicked(world, dbg_player, zox_tst_nodegraph_reference(world, list, reads[1]));
            break;
        }
        case 2: {
            zox_tst_waiting = "the clicked tag's variable selected";
            const entity tag = zox_tst_nodegraph_reference(world, list, reads[1]);
            if (zox_get_link(world, window, NodegraphSelectedLink) != box || !tag || !zox_has(tag, PanBase)) {
                return 0;
            }
            zox_tst_check(zox_get_link(world, reads[1], VariableLink) == box, "a tag clicked wired its pin to another variable");
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("nodegraph_references.bmp"));
            break;
        }
        case 3: {
            zox_tst_waiting = "the screenshot";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            const int4 place = zox_getv(zox_tst_nodegraph_reference(world, list, reads[1]), PanBase);
            nodegraph_view_menu(world, list, dbg_player, (int2) { place.x, place.y });
            break;
        }
        case 4: {
            zox_tst_waiting = "its menu's disconnect";
            const entity item = zox_tst_nodegraph_edit_item_kind(world, list, nodegraph_menu_disconnect);
            if (!item) {
                return 0;
            }
            on_element_clicked(world, dbg_player, item);
            break;
        }
        default:
            zox_tst_waiting = "the pin free, its tag gone";
            if (zox_get_link(world, reads[1], VariableLink) || zox_tst_nodegraph_reference(world, list, reads[1])) {
                return 0;
            }
            zox_tst_check(zox_valid(box) && zox_get_link(world, reads[0], VariableLink) == box,
                "a pin disconnected took the variable from another");
            return 1;
    }
    step++;
    return 0;
}

static void zox_tst_nodegraph_references_check(ecs* world) {
    if (zox_valid(zox_tst_nodegraph_references_graph)) {
        zox_delete(zox_tst_nodegraph_references_graph);
    }
}

// tst: nodegraph_spread, nodes put on and against each other: drawn apart, in their order, their places as they were
static byte zox_tst_nodegraph_spread_ready(ecs* world) {
    const int2 puts[] = { { 0, 0 }, { 100, 0 }, { 110, -20 }, { 0, -60 }, { 2000, 0 } };
    const int count = sizeof(puts) / sizeof(*puts);
    const entity graph = spawn_nodegraph(world, 0, "tst_spread");
    entity nodes[sizeof(puts) / sizeof(*puts)];
    for (int i = 0; i < count; i++) {
        nodes[i] = spawn_node_leaf(world, prefab_node);
        zox_set_parent_non_fragment(world, nodes[i], graph);
        spawn_node_input(world, nodes[i], zox_id(PinSize), 0, 0);
        zox_setv(nodes[i], NodegraphPlace, puts[i]);
        new_link_single_node(world, i ? nodes[i - 1] : graph, nodes[i]);
    }
    NodegraphViewNode_array_d* drawn = nodegraph_view_collect(world, graph);
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    const NodegraphViewLayout layout = nodegraph_view_measure(world, drawn, variables, 0, 0);
    zox_tst_check(layout.start + nodegraph_view_panel.x / 2 + 50 + layout.wire_space == -drawn->data[0].width / 2, "Start at [%i] isn't beside the first card", layout.start);
    zox_tst_check((int) drawn->size == count, "[%i] nodes drawn", (int) drawn->size);
    for (size_t i = 0; i < drawn->size; i++) {
        const NodegraphViewNode a = drawn->data[i];
        for (size_t j = 0; j < i; j++) {
            const NodegraphViewNode b = drawn->data[j];
            zox_tst_check(abs(a.at.x - b.at.x) >= (a.width + b.width) / 2 || a.at.y + nodegraph_card_above() <= b.at.y - b.below ||
                b.at.y + nodegraph_card_above() <= a.at.y - a.below, "cards [%i] and [%i] overlap", (int) i, (int) j);
        }
        const size_t of = a.node == nodes[0] ? 0 : a.node == nodes[count - 1] ? count - 1 : 1;
        zox_tst_check(of == 1 || int2_equals(a.at, puts[of]), "a card with nothing in its way moved");
    }
    for (int i = 0; i < count; i++) {
        zox_tst_check(int2_equals(zox_getv(nodes[i], NodegraphPlace), puts[i]), "drawing node [%i] changed its place", i);
    }
    dispose_entity_array_d(variables);
    dispose_NodegraphViewNode_array_d(drawn);
    zox_delete(graph);
    return 1;
}

// tst: nodegraph_follow, a window on a graph edited from outside it (/graph) shows all of it; once panned it's left alone
static byte zox_tst_nodegraph_follow_ready(ecs* world) {
    static entity window, graph;
    static int step;
    static int3 panned;
    zox_tst_progress(step);
    if (!zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    if (!step) {
        graph = spawn_nodegraph(world, 0, "tst_follow");
        const entity first = spawn_node_leaf(world, prefab_node);
        new_link_single_node(world, graph, first);
        zox_setv(first, NodegraphPlace, int2_zero);
        window = spawn_nodegraph_window(world, get_editor_canvas(world), graph);
        step++;
        return 0;
    }
    const entity list = get_editor_window_list(world, window);
    zox_tst_waiting = "the view drawn";
    if (!list || zox_getv(window, NodegraphRedraw) || !zox_getv(window, NodegraphFitted).z) {
        return 0;
    }
    if (step == 1 || step == 3) {
        if (step == 3) {
            pan_view_pan(world, list, (int2) { 30, 0 });
            panned = nodegraph_window_looks(world, list);
        }
        const entity node = spawn_node_leaf(world, prefab_node);
        zox_set_parent_non_fragment(world, node, graph);
        zox_setv(node, NodegraphPlace, ((int2) { step == 1 ? 1000 : 2000, 0 }));
        nodegraph_show_edit(world, graph, 0, 1);
    } else if (step == 2) {
        const int2 size = zox_getv(list, LayoutSize);
        entity_array_d* cards = zox_children_collect(world, list, zox_id(NodegraphCard));
        zox_tst_check(cards->size == 2, "[%i] cards, not 2", (int) cards->size);
        for (size_t i = 0; i < cards->size; i++) {
            const int x = zox_getv(cards->data[i], LayoutPosition).x - zox_getv(list, ListScrollX);
            zox_tst_check(abs(x) + zox_getv(cards->data[i], LayoutSize).x / 2 <= size.x / 2, "a card at [%i] is out of a view [%i] wide", x, size.x);
        }
        dispose_entity_array_d(cards);
    } else {
        zox_tst_check(int3_equals(panned, nodegraph_window_looks(world, list)), "a view panned by hand was fitted again");
        zox_delete(graph);
        return 1;
    }
    step++;
    return 0;
}
