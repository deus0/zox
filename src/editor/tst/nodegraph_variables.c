// tst: nodegraph_variables, the variables' panel and what's dragged on the view, by the mouse
//  - a graph of two nodes with a variable "box", nothing wired; the panel open with box's row
//  - box's row dragged onto the view: placed there (VariableReference), the variable and its pins as they were
//  - the placed one's socket dragged onto the first's input: wired from there, one wire to it, no name on the pin; a click is not
//    counted: nothing's left chosen to wire from
//  - the placed one dragged by its name: moved, still wired. box's row dragged onto the second's input: wired, named on the pin
//  - the second's output dragged onto nothing: the create menu, its search typed in leaves the one kind, Enter makes it there
//    after the second, its input wired from that output
//  - saves tst/nodegraph_variables.bmp and nodegraph_search.bmp to look at
static entity zox_tst_nodegraph_variables_graph;

static entity zox_tst_nodegraph_variables_sink(ecs* world) {
    const entity e = spawn_node_leaf(world, prefab_node);
    set_ZoxName(world, e, "sink");
    spawn_node_input(world, e, zox_id(PinIn), 0, 0);
    return e;
}

// a pin's or a placed variable's socket
static entity zox_tst_nodegraph_variables_socket(ecs* world, entity list, entity pin) {
    entity_array_d* children = zox_children_collect(world, list, zox_id(NodegraphDrag));
    entity found = 0;
    for (size_t i = 0; i < children->size; i++) {
        found = zox_get_link(world, children->data[i], NodegraphSocketLink) == pin ? children->data[i] : found;
    }
    dispose_entity_array_d(children);
    return found;
}

// e dragged to a point with the mouse, called each frame till it's 1: over it, pressed, dragged, there, let go
static byte zox_tst_nodegraph_drag(ecs* world, entity window, entity e, int2 to) {
    static byte stage;
    static int2 from;
    static entity pressed;
    const entity canvas = zox_get_parent_by_id(world, window, zox_id(Canvas));
    if (!stage) {
        static zox_tst_ui_settle settle;
        if (!zox_valid(e) || !zox_tst_ui_settled(world, canvas, e, &settle) || !zox_tst_ui_pointer_position(world, canvas, e, &from)) {
            zox_tst_waiting = "what's dragged to be still";
            return 0;
        }
        zox_tst_mouse(from, 0);
        stage = zox_tst_mouse_target(world, dbg_player) == e;
        pressed = e;
        zox_tst_waiting = "what's dragged under the mouse";
    } else if (stage == 1 && e != pressed) {
        zox_tst_mouse(from, 0);     // the view drawn again (its preview's run is done) in the frame it was pressed
        stage = 0;
    } else if (stage == 1) {
        zox_tst_mouse(from, 1);
        stage = zox_valid(e) && zox_getv(e, DraggableState);
        stage += 1;
        zox_tst_waiting = "it held";
    } else if (stage == 2) {
        zox_tst_mouse((int2) { (from.x + to.x) / 2, (from.y + to.y) / 2 }, 1);
        stage += zox_get_link(world, window, NodegraphDragLink) == e;
        zox_tst_waiting = "it dragged";
    } else if (stage == 3) {
        zox_tst_mouse(to, 1);
        stage++;
    } else if (stage == 4) {
        zox_tst_mouse(to, 0);
        stage++;
    } else if (!zox_get_link(world, window, NodegraphDragLink) && !zox_getv(window, NodegraphRedraw)) {
        stage = 0;
        return 1;
    } else {
        zox_tst_waiting = "it dropped";
    }
    return 0;
}

static byte zox_tst_nodegraph_variables_ready(ecs* world) {
    static entity canvas, window, list, box, in[2], out, reference;
    static int2 to;
    static int step;
    zox_tst_progress(step);
    canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    if (step == 1) {
        zox_tst_waiting = "the view drawn";
        list = window ? get_editor_window_list(world, window) : 0;
        if (!list || zox_getv(window, NodegraphRedraw) || !zox_tst_nodegraph_view_panel(world, list, box)) {
            return 0;
        }
        step++;
        return 0;
    }
    int2 middle;
    if (step > 1 && !zox_tst_ui_pointer_position(world, canvas, list, &middle)) {
        return 0;
    }
    switch (step) {
        case 0: {
            canvas = get_editor_canvas(world);
            add_node_kind("tst sink", zox_tst_nodegraph_variables_sink);    // this test's only
            const entity graph = spawn_nodegraph(world, 0, "tst_variables_graph");
            zox_tst_nodegraph_variables_graph = graph;
            box = spawn_node_variable(world, graph, "box");
            zox_setv(box, Byte3Value, byte3_single(8));
            entity previous = graph;
            for (int i = 0; i < 2; i++) {
                const entity node = spawn_node_leaf(world, prefab_node);
                set_ZoxName(world, node, i ? "second" : "first");
                new_link_single_node(world, previous, node);
                in[i] = spawn_node_input(world, node, zox_id(PinSize), 0, 0);
                previous = node;
            }
            out = spawn_node_output(world, previous, zox_id(PinOut));
            window = spawn_nodegraph_window(world, canvas, graph);
            zox_remove(window, NodegraphVariablesHidden);
            break;
        }
        case 2:
            to = int2_add(middle, (int2) { 20, -150 });
            if (!zox_tst_nodegraph_drag(world, window, zox_tst_nodegraph_view_panel(world, list, box), to)) {
                return 0;
            }
            break;
        case 3: {
            zox_tst_waiting = "box placed on the view";
            reference = zox_get_child_by_id(world, zox_tst_nodegraph_variables_graph, zox_id(VariableReference));
            const entity button = reference ? zox_tst_nodegraph_view_panel(world, list, reference) : 0;
            int2 at;
            if (!button || !zox_has(button, PanBase) || !zox_tst_ui_pointer_position(world, canvas, button, &at)) {
                return 0;
            }
            zox_tst_check(zox_get_link(world, reference, VariableLink) == box, "what's placed isn't box");
            zox_tst_check(abs(at.x - to.x) <= 3 && abs(at.y - to.y) <= 3, "dropped at [%ix%i], placed at [%ix%i]", to.x, to.y, at.x, at.y);
            zox_tst_check(!zox_get_link(world, in[0], VariableLink) && !zox_get_link(world, in[1], VariableLink), "placing it wired it");
            zox_tst_check(!zox_get_link(world, window, NodegraphSourceLink), "its drop counted as a click");
            break;
        }
        case 4: {
            const entity input = zox_tst_nodegraph_variables_socket(world, list, in[0]);
            if (input) {
                zox_tst_ui_pointer_position(world, canvas, input, &to);
            }
            if (!zox_tst_nodegraph_drag(world, window, zox_tst_nodegraph_variables_socket(world, list, reference), to)) {
                return 0;
            }
            zox_tst_check(zox_get_link(world, in[0], VariableLink) == box, "the first's input isn't wired to box");
            zox_tst_check(nodegraph_pin_reference(world, in[0]) == reference, "the first's input isn't wired from where box is placed");
            zox_tst_check(!zox_tst_nodegraph_reference(world, list, in[0]), "a pin with a wire names its variable too");
            break;
        }
        case 5:
            to = int2_add(middle, (int2) { -60, -190 });
            if (!zox_tst_nodegraph_drag(world, window, zox_tst_nodegraph_view_panel(world, list, reference), to)) {
                return 0;
            }
            zox_tst_check(nodegraph_pin_reference(world, in[0]) == reference, "moving a placed variable unwired it");
            break;
        case 6: {
            const entity input = zox_tst_nodegraph_variables_socket(world, list, in[1]);
            if (input) {
                zox_tst_ui_pointer_position(world, canvas, input, &to);
            }
            if (!zox_tst_nodegraph_drag(world, window, zox_tst_nodegraph_view_panel(world, list, box), to)) {
                return 0;
            }
            zox_tst_check(zox_get_link(world, in[1], VariableLink) == box, "box dropped on an input isn't wired to it");
            zox_tst_check(zox_tst_nodegraph_reference(world, list, in[1]) != 0, "the input it was dropped on doesn't name it");
            break;
        }
        case 7: {
            // its pins are wider wired: the last's output back in the window
            static zox_tst_ui_settle settle;
            zox_tst_waiting = "the view still";
            if (zox_getv(list, ListScrollX) < 200) {
                pan_view_pan(world, list, (int2) { -200, 0 });
                return 0;
            }
            if (!zox_tst_ui_settled(world, canvas, zox_tst_nodegraph_variables_socket(world, list, out), &settle)) {
                return 0;
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("nodegraph_variables.bmp"));
            break;
        }
        case 8:
            zox_tst_waiting = "the screenshot";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            if (zox_getv(list, ListZoom) == 1) {    // zoomed out from here: its menu's as big, and together
                pan_view_set_zoom(world, list, 0.5f);
                return 0;
            }
            to = int2_add(middle, (int2) { 150, -150 });
            if (!zox_tst_nodegraph_drag(world, window, zox_tst_nodegraph_variables_socket(world, list, out), to)) {
                return 0;
            }
            break;
        case 9: {
            zox_tst_waiting = "the create menu's search";
            const entity field = zox_get_child_by_id(world, list, zox_id(NodegraphSearch));
            if (!field || field != input_field_focus || !zox_tst_nodegraph_edit_item(world, list, "tst sink")) {
                return 0;
            }
            zox_tst_check(!zox_tst_nodegraph_edit_item_kind(world, list, nodegraph_menu_save), "a dropped wire's menu saves the graph");
            add_text_typed("TST SI");
            break;
        }
        case 10: {
            zox_tst_waiting = "one kind left by the search";
            entity_array_d* items = zox_children_collect(world, list, zox_id(NodegraphMenuKind));
            const size_t count = items->size;
            dispose_entity_array_d(items);
            char* text = input_field_value(world, input_field_focus);
            const byte typed = !strcmp(text, "TST SI");
            free(text);
            const entity item = zox_tst_nodegraph_edit_item(world, list, "tst sink");
            static zox_tst_ui_settle settle;
            if (!typed || count != 1 || !item || !zox_has(item, PanBase) || !zox_tst_ui_settled(world, canvas, item, &settle)) {
                return 0;
            }
            const int2 by = zox_getv(item, LayoutPosition), search = zox_getv(input_field_focus, LayoutPosition);
            zox_tst_check(abs(by.x - search.x) <= 2 && abs(by.y - search.y) <= nodegraph_view_panel.y + 4,
                "the found kind at [%ix%i], its search at [%ix%i]", by.x, by.y, search.x, search.y);
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("nodegraph_search.bmp"));
            break;
        }
        case 11:
            zox_tst_waiting = "the second screenshot";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            zox_add(zox_get_child_by_id(world, list, zox_id(NodegraphSearch)), TextInputSubmitted);
            break;
        default: {
            zox_tst_waiting = "a sink after the second, wired from it";
            const entity second = zox_get_parent(world, out), sink = zox_get_link(world, second, NodeLink);
            const entity taken = sink ? find_node_pin(world, sink, zox_id(NodeInput), zox_id(PinIn)) : 0;
            if (!taken || zox_get_link(world, taken, VariableLink) != out) {
                return 0;
            }
            zox_tst_check(zox_has(sink, NodegraphPlace), "the node made isn't where the wire was dropped");
            return 1;
        }
    }
    step++;
    return 0;
}

static void zox_tst_nodegraph_variables_check(ecs* world) {
    zox_tst_mouse_end();
    if (zox_valid(zox_tst_nodegraph_variables_graph)) {
        zox_delete(zox_tst_nodegraph_variables_graph);
    }
}

// tst: nodegraph_variables_list, the panel's list with more variables than fit
//  - 24 floats "speed n" and a color "sky": the list is no higher than the window, the wheel scrolls it and not the graph
//  - a row clicked is chosen and stays folded; its arrow unfolds it, its name and value fields under it. Neither spawns anything
//    that was there again: every part of the graph and the panel is the one it was, still with its texture
//  - "COL" typed in the search leaves sky, by its type; "speed 7" the speeds with a 7; cleared they're all there again
//  - + lists the types, its search focused and empty; "flo ve" leaves one, Enter adds it: last, unfolded, its name being typed
//  - saves tst/nodegraph_variables_list.bmp to look at
static entity zox_tst_nodegraph_list_graph;

static uint zox_tst_nodegraph_list_rows(ecs* world, entity view, entity tag) {
    const entity rows = nodegraph_variables_list(world, view);
    if (!rows) {
        return 0;
    }
    entity_array_d* children = zox_children_collect(world, rows, tag);
    const uint count = children->size;
    dispose_entity_array_d(children);
    return count;
}

static void zox_tst_nodegraph_list_type(ecs* world, entity view, const char* text) {
    const entity field = zox_get_child_by_id(world, view, zox_id(NodegraphSearch));
    input_field_set_focus(world, field);
    add_text_typed(text);
}

// what's drawn of the graph and its variables now; what of it is another, or blank, later
static entity_array_d* zox_tst_nodegraph_list_parts;

static void zox_tst_nodegraph_list_note(ecs* world, entity view, entity list) {
    zox_tst_nodegraph_list_parts = create_entity_array_d(initial_dynamic_array_size);
    const entity from[] = { list, view, nodegraph_variables_list(world, view) };
    for (int i = 0; i < 3; i++) {
        entity_array_d* children = zox_children_collect(world, from[i], i == 1 ? zox_id(NodegraphVariables) : zox_id(NodegraphKey));
        for (size_t j = 0; j < children->size; j++) {
            entity_array_d_add(zox_tst_nodegraph_list_parts, children->data[j]);
        }
        dispose_entity_array_d(children);
    }
}

static void zox_tst_nodegraph_list_kept(ecs* world, const char* after) {
    const entity_array_d* parts = zox_tst_nodegraph_list_parts;
    uint gone = 0, blank = 0;
    for (size_t i = 0; i < parts->size; i++) {
        const entity e = parts->data[i];
        gone += !zox_valid(e);
        blank += zox_valid(e) && zox_has(e, TextureGPULink) && !zox_getv(e, TextureGPULink);
    }
    zox_tst_check(parts->size > 50, "only [%i] parts of the graph to keep", (int) parts->size);
    zox_tst_check(!gone && !blank, "%s: of [%i] parts [%u] were made again, [%u] are blank", after, (int) parts->size, gone, blank);
}

static byte zox_tst_nodegraph_variables_list_ready(ecs* world) {
    static entity canvas, window, list, view, first, sky;
    static int step;
    static float zoom;
    zox_tst_progress(step);
    canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas || (step && zox_getv(window, NodegraphRedraw))) {
        return 0;
    }
    const entity rows = step > 1 ? nodegraph_variables_list(world, view) : 0;
    int2 at;
    switch (step) {
        case 0: {
            canvas = get_editor_canvas(world);
            const entity graph = spawn_nodegraph(world, 0, "tst_variables_list");
            zox_tst_nodegraph_list_graph = graph;
            char name[16];
            for (int i = 0; i < 24; i++) {
                snprintf(name, sizeof(name), "speed %i", i);
                const entity variable = spawn_node_variable(world, graph, name);
                zox_setv(variable, FloatValue, 0.5f);
                first = i ? first : variable;
            }
            sky = spawn_node_variable(world, graph, "sky");
            zox_setv(sky, ColorValue, color_white);
            window = spawn_nodegraph_window(world, canvas, graph);
            zox_remove(window, NodegraphVariablesHidden);
            break;
        }
        case 1:
            zox_tst_waiting = "every variable's row";
            list = get_editor_window_list(world, window);
            view = list ? zox_get_parent(world, list) : 0;
            if (!view || zox_tst_nodegraph_list_rows(world, view, zox_id(FoldArrow)) != 25) {
                return 0;
            }
            break;
        case 2: {
            zox_tst_waiting = "the mouse over its list";
            static zox_tst_ui_settle settle;
            zox_tst_check(zox_getv(rows, LayoutSize).y < zox_getv(view, LayoutSize).y, "the list's higher than its window");
            if (!zox_tst_ui_settled(world, canvas, rows, &settle) || !zox_tst_ui_pointer_position(world, canvas, rows, &at)) {
                return 0;
            }
            zox_tst_mouse(at, 0);
            if (!is_ui_within(world, zox_tst_mouse_target(world, dbg_player), rows)) {
                return 0;
            }
            zoom = zox_getv(list, ListZoom);
            zox_tst_mouse_wheel(-3);
            break;
        }
        case 3:
            zox_tst_waiting = "its list scrolled";
            zox_tst_mouse_wheel(0);
            if (!zox_getv(rows, ListScrollY)) {
                return 0;
            }
            zox_tst_check(zox_getv(list, ListZoom) == zoom, "the wheel over the list zoomed the graph");
            zox_tst_check(zox_has(rows, Selectable), "between its rows the pointer's on the graph");
            zox_tst_nodegraph_list_note(world, view, list);
            on_element_clicked(world, dbg_player, zox_tst_nodegraph_view_panel(world, list, first));
            break;
        case 4:
            zox_tst_waiting = "a row chosen";
            if (zox_get_link(world, window, NodegraphSourceLink) != first) {
                return 0;
            }
            zox_tst_check(!zox_tst_nodegraph_values_field(world, list, first), "a row clicked unfolded it");
            zox_tst_check(zox_getv(rows, ListScrollY) != 0, "choosing a row scrolled its list back");
            zox_tst_nodegraph_list_kept(world, "a row chosen");
            on_element_clicked(world, dbg_player, zox_tst_nodegraph_variables_arrow(world, list, first));
            break;
        case 5:
            zox_tst_waiting = "it unfolded";
            if (!zox_tst_nodegraph_values_field(world, list, first)) {
                return 0;
            }
            zox_tst_nodegraph_list_kept(world, "a row unfolded");
            dispose_entity_array_d(zox_tst_nodegraph_list_parts);
            zox_tst_nodegraph_list_type(world, view, "COL");
            break;
        case 6:
            zox_tst_waiting = "sky found by its type";
            if (zox_tst_nodegraph_list_rows(world, view, zox_id(FoldArrow)) != 1) {
                return 0;
            }
            zox_tst_check(zox_tst_nodegraph_view_panel(world, list, sky) != 0, "a color's search found another");
            input_field_set_value(world, zox_get_child_by_id(world, view, zox_id(NodegraphSearch)), "");
            zox_tst_nodegraph_list_type(world, view, "speed 7");
            break;
        case 7:
            zox_tst_waiting = "the speeds with a 7";
            if (zox_tst_nodegraph_list_rows(world, view, zox_id(FoldArrow)) != 2) {
                return 0;
            }
            input_field_set_value(world, zox_get_child_by_id(world, view, zox_id(NodegraphSearch)), "");
            nodegraph_window_refresh(world, window);
            break;
        case 8:
            zox_tst_waiting = "all of them again";
            if (zox_tst_nodegraph_list_rows(world, view, zox_id(FoldArrow)) != 25) {
                return 0;
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("nodegraph_variables_list.bmp"));
            break;
        case 9:
            zox_tst_waiting = "the screenshot";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            input_field_set_focus(world, zox_tst_nodegraph_values_field(world, list, first));  // + takes the keys from it
            zox_add(window, NodegraphVariablesAdding);
            nodegraph_window_refresh(world, window);
            break;
        case 10: {
            zox_tst_waiting = "the types, their search focused";
            const entity field = zox_get_child_by_id(world, view, zox_id(NodegraphSearch));
            if (zox_tst_nodegraph_list_rows(world, view, zox_id(NodegraphMenuKind)) != nodegraph_variable_types_count ||
                field != input_field_focus) {
                return 0;
            }
            add_text_typed("flo ve");
            break;
        }
        case 11:
            zox_tst_waiting = "one type left";
            if (zox_tst_nodegraph_list_rows(world, view, zox_id(NodegraphMenuKind)) != 1) {
                return 0;
            }
            zox_add(zox_get_child_by_id(world, view, zox_id(NodegraphSearch)), TextInputSubmitted);
            break;
        default: {
            zox_tst_waiting = "a float vector added, its name to type";
            entity_array_d* variables = zox_children_collect(world, zox_tst_nodegraph_list_graph, zox_id(NodeVariable));
            const entity added = variables->size == 26 ? variables->data[25] : 0;
            dispose_entity_array_d(variables);
            if (!added || !zox_tst_nodegraph_values_field(world, list, added) || !zox_valid(input_field_focus) ||
                !zox_has(input_field_focus, NodegraphVariableName)) {
                return 0;
            }
            zox_tst_check(zox_has(added, Float3Value), "what's added isn't a float vector");
            zox_tst_check(zox_getv(input_field_focus, Target) == added, "another's name is being typed");
            return 1;
        }
    }
    step++;
    return 0;
}

static void zox_tst_nodegraph_variables_list_check(ecs* world) {
    zox_tst_mouse_end();
    if (zox_valid(zox_tst_nodegraph_list_graph)) {
        zox_delete(zox_tst_nodegraph_list_graph);
    }
}

// tst: graph_command, a graph made and edited by /graph's lines alone, no window (eve/graph_command.c)
//  - each line run as the terminal and the control pipe do, its reply waited for, then what it did checked
static entity zox_tst_graph_command_node(ecs* world) {
    static byte made;
    const entity e = spawn_node_leaf(world, prefab_node);
    set_ZoxName(world, e, made++ ? "second" : "first");
    const entity input = spawn_node_input(world, e, zox_id(PinA), 0, 0);
    zox_setv(input, FloatValue, 1);
    return e;
}

static byte zox_tst_graph_command_ready(ecs* world) {
    static const struct { const char* line; const char* reply; } lines[] = {
        { "new tst_command", "tst_command" },
        { "variable tst_command float width", "Added" },
        { "variable tst_command float width", "It has one" },
        { "add tst_command tst_command_kind 40 60", "Added" },
        { "add tst_command tst_command_kind", "Added" },
        { "add tst_command nothing", "No such kind" },
        { "set tst_command width 2.5", "Set" },
        { "set tst_command width wide", "It can't be" },
        { "wire tst_command width first.A", "Wired" },
        { "set tst_command first.A 3", "It's wired" },
        { "place tst_command width -200 10", "Placed" },
        { "name tst_command width wide", "Named" },
        { "show tst_command", "A <- wide" },
        { "unwire tst_command first.A", "Unwired" },
        { "set tst_command first.A 3", "Set" },
        { "show tst_command first", "A = 3" },
        { "delete tst_command wide", "Deleted" },
        { "delete tst_command first", "Deleted" },
        { "delete tst_command size", "Deleted" },
        { "add tst_command fill", "Added" },
        { "delete tst_command fill", "Deleted" },
        { "show tst_command", "0 variables, 2 nodes" },
    };
    static entity request, manager;
    static uint line;
    zox_tst_progress(line);
    if (!manager) {
        manager = zox_new();
        spawn_arg(world, manager, "graph");
        add_node_kind("tst command kind", zox_tst_graph_command_node);
        return 0;
    }
    if (!request) {
        request = invoke_arg(world, find_arg(world, manager, "graph"), 0, lines[line].line);
        return 0;
    }
    zox_tst_waiting = lines[line].line;
    if (!zox_has(request, ArgResult)) {
        return 0;
    }
    const char* said = zox_get(request, ArgResult)->value;
    zox_tst_check(strstr(said, lines[line].reply) != NULL, "/graph %s: [%s], not [%s]", lines[line].line, said, lines[line].reply);
    zox_delete(request);
    request = 0;
    if (++line < sizeof(lines) / sizeof(*lines)) {
        return 0;
    }
    entity_array_d* graphs = graph_command_graphs(world);
    for (size_t i = 0; i < graphs->size; i++) {
        const char* name = zox_has(graphs->data[i], ZoxName) ? zox_getv(graphs->data[i], ZoxName) : "";
        if (!strcmp(name, "tst_command")) {
            zox_tst_check(!zox_get_child_by_id(world, graphs->data[i], zox_id(VariableReference)), "a deleted variable is still placed");
            zox_delete(graphs->data[i]);
        }
    }
    dispose_entity_array_d(graphs);
    zox_delete(manager);
    return 1;
}
