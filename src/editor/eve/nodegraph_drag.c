// What's dragged on a graph's view (NodegraphDrag): let go past a click's shake it's dropped, its click doesn't count
//  - a variable of the panel: onto an input it's wired, onto the view it's placed there (VariableReference)
//  - a pin, or a placed variable's: a wire follows the pointer, onto a pin that takes it it's wired, over nothing the create
//    menu shows with what it could go to. A node's way on goes to a node, the same
//  - a node by its title, a placed variable by its name: moved
//  - a redraw waits for what's held to be let go (nodegraph_window_held), a graph can be edited by /graph meanwhile. The element
//    stays its drag's till then (NodegraphDragLink)
#define nodegraph_drag_least 4      // pixels, less is a click
#define nodegraph_drop_reach 10     // from a pin's socket, at zoom 1

// where a pointer is in an element, canvas pixels from its middle; 1 if it's within it
static byte nodegraph_pointer_in(ecs* world, entity e, entity pointer, int2* local) {
    const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas));
    CanvasViewport viewport;
    if (!get_canvas_viewport(world, canvas, &viewport) || !viewport.size.x || !viewport.size.y) {
        return 0;
    }
    const int2 at = zox_getv(pointer, ZevicePointerPosition), size = zox_getv(canvas, LayoutSize);
    const int4 bounds = get_element_pointer_bounds(world, &viewport, e, zox_getv(e, Position2), zox_getv(e, LayoutSize));
    *local = (int2) { (at.x - (bounds.x + bounds.y) / 2) * size.x / viewport.size.x,
        (at.y - (bounds.z + bounds.w) / 2) * size.y / viewport.size.y };
    return is_in_pointer_bounds(bounds, at);
}

static byte nodegraph_pointer_on_variables(ecs* world, entity view, entity pointer, entity dragged) {
    entity_array_d* parts = zox_children_collect(world, view, zox_id(NodegraphVariables));
    byte on = 0;
    int2 local;
    for (size_t i = 0; i < parts->size && !on; i++) {
        on = parts->data[i] != dragged && nodegraph_pointer_in(world, parts->data[i], pointer, &local);
    }
    dispose_entity_array_d(parts);
    return on;
}

// what an element of the view stands for
static entity nodegraph_drag_of(ecs* world, entity e) {
    const entity socket = zox_get_link(world, e, NodegraphSocketLink);
    const entity of = socket ? socket : zox_has(e, Target) ? zox_getv(e, Target) : 0;
    return zox_valid(of) ? of : 0;
}

// the pin of a kind (NodeInput, NodeOutput, VariableReference) at a point, its socket or its name; 0 if none
static entity nodegraph_pin_at(ecs* world, entity list, int2 at, entity kind) {
    entity found = 0;
    iter it = zox_children(world, list);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            const PanBase* base = zox_get(it.entities[i], PanBase);
            const entity pin = base && !zox_has(it.entities[i], NodegraphExecOutput) ? nodegraph_drag_of(world, it.entities[i]) : 0;
            if (pin && zox_has_id(pin, kind) && abs(at.x - base->value.x) <= base->value.z / 2 + nodegraph_drop_reach &&
                abs(at.y - base->value.y) <= int_max(base->value.w / 2, nodegraph_drop_reach)) {
                found = pin;
            }
        }
    }
    return found;
}

// the wire from a dragged pin's socket to the pointer, at the view's zoom
static void nodegraph_drag_wire(ecs* world, entity list, entity e, entity pointer) {
    const entity pin = nodegraph_drag_of(world, e);
    const byte runs = zox_has(e, NodegraphExecOutput);
    entity from = zox_get_link(world, e, NodegraphSocketLink) ? e : 0, line = 0;
    iter it = zox_children(world, list);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity child = it.entities[i];
            line = zox_has(child, NodegraphDragWire) ? child : line;
            from = !from && zox_get_link(world, child, NodegraphSocketLink) == pin ? child : from;
        }
    }
    if (!from || !pin) {
        return;
    }
    int2 local;
    nodegraph_pointer_in(world, list, pointer, &local);
    const int2 start = zox_getv(from, LayoutPosition);
    const int2 end = { local.x + zox_getv(list, ListScrollX), local.y - zox_getv(list, ListScrollY) };
    if (!line) {
        const byte placed = zox_has(pin, VariableReference);
        const color tint = runs ? nodegraph_socket_color : placed ?
            nodegraph_variable_tint(world, zox_get_link(world, pin, VariableLink)) : nodegraph_pin_info(world, pin).tint;
        line = spawn_ui_line2(world, list, start, end, float2_half, float2_half, tint, 3, 0, float2_zero, int2_zero,
            zox_getv(list, Layer) + 7);
        zox_setv(line, BonusLayer, 6);
        zox_add(line, NodegraphDragWire);
    } else {
        zox_set(line, LayoutLinePoints, { start, end });
    }
    zox_add(list, ListPositionDirty);
}

// a variable's row dragged: a copy of it with the pointer, in the view (the row's list clips it)
static void nodegraph_drag_copy(ecs* world, entity view, entity e, entity pointer) {
    int2 at;
    nodegraph_pointer_in(world, view, pointer, &at);
    const entity copy = zox_get_child_by_id(world, view, zox_id(NodegraphDragCopy));
    if (copy) {
        zox_setv(copy, LayoutPosition, at);
        return;
    }
    char label[80];
    get_editor_entity_label(world, nodegraph_drag_of(world, e), label, sizeof(label));
    const entity2 made = spawn_styled_panel_button(world, view, label, at, (int2) { 120, nodegraph_variables_row.y },
        zox_alignment_centre, nodegraph_pin_font, zox_id(PanelHeader));
    nodegraph_view_layer(world, view, made.x, nodegraph_variables_layer + 7);
    zox_setv(made.y, Layer, zox_getv(view, Layer) + nodegraph_variables_layer + 8);
    zox_remove(made.x, Selectable);     // what's under it is what it's dropped on
    zox_add(made.x, NodegraphDragCopy);
}

// a dragged pin let go at a point of the view: 1 if it's the create menu's now
static byte nodegraph_drop_wire(ecs* world, entity window, entity list, entity e, int2 at) {
    const entity pin = nodegraph_drag_of(world, e), graph = zox_getv(window, Target);
    const entity under = nodegraph_view_at(world, list, at);
    if (zox_has(e, NodegraphExecOutput)) {
        const entity next = under && zox_has(under, NodeInput) ? zox_get_parent(world, under) : under;
        if (next && zox_has(next, Node) && nodegraph_change_execution(world, graph, pin, next)) {
            nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
        }
    } else if (zox_has(pin, NodeInput)) {
        const entity output = nodegraph_pin_at(world, list, at, zox_id(NodeOutput));
        const entity source = output ? output : nodegraph_pin_at(world, list, at, zox_id(VariableReference));
        if (source) {
            nodegraph_window_wire(world, window, pin, source);
            return 0;
        }
    } else {
        const entity input = nodegraph_pin_at(world, list, at, zox_id(NodeInput));
        if (input) {
            nodegraph_window_wire(world, window, input, pin);
            return 0;
        }
    }
    if (under || pin == graph) {        // its start's let go over nothing: as it was
        return 0;
    }
    nodegraph_drop_menu(world, list, pin, at);
    return 1;
}

static void nodegraph_drop(ecs* world, entity window, entity list, entity e, entity pointer) {
    zox_remove(window, NodegraphFollow);
    const entity of = nodegraph_drag_of(world, e), graph = zox_getv(window, Target);
    const entity view = zox_get_parent(world, list);
    int2 local;
    const byte on = nodegraph_pointer_in(world, list, pointer, &local) &&
        !nodegraph_pointer_on_variables(world, view, pointer, e);
    const int2 at = pan_view_point(world, list, local);
    const entity copy = zox_get_child_by_id(world, view, zox_id(NodegraphDragCopy));
    if (copy) {
        zox_delete(copy);
    }
    if (of && zox_valid(graph) && on) {
        if (zox_has(e, DragStays) && !zox_has(of, NodeVariable)) {
            if (nodegraph_drop_wire(world, window, list, e, at)) {
                return;     // redrawn with its menu
            }
        } else if (zox_has(of, NodeVariable)) {
            const entity input = nodegraph_pin_at(world, list, at, zox_id(NodeInput));
            if (input) {
                nodegraph_window_wire(world, window, input, of);
            } else if (!nodegraph_view_at(world, list, at)) {
                nodegraph_place_variable(world, graph, of, at);
            }
        } else if (zox_has(of, Node) || zox_has(of, VariableReference)) {
            const float zoom = zox_getv(list, ListZoom);
            const int2 moved = zox_getv(e, LayoutPosition);
            zox_setv(of, NodegraphPlace, ((int2) { (int) roundf(moved.x / zoom),
                (int) roundf(moved.y / zoom) - (zox_has(of, Node) ? nodegraph_title_offset : 0) }));
        }
    }
    nodegraph_window_refresh(world, window);
}

// told each frame of a drag and as it's let go (interaction/sys/drag.c)
static void nodegraph_drag_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity window = zox_get_parent_by_id(world, e, zox_id(NodegraphUI));
        const entity pointer = zox_get_link(world, e, ZeviceLink);
        if (!window || !zox_valid(pointer) || !zox_has(pointer, ZevicePointer) || !zox_has(pointer, ZevicePointerPosition)) {
            continue;
        }
        const entity list = get_editor_window_list(world, window);
        const byte dragged = zox_get_link(world, window, NodegraphDragLink) == e;
        if (!zox_getv(e, DraggableState)) {
            if (dragged) {
                nodegraph_drop(world, window, list, e, pointer);
            } else {
                zox_setv(e, PanMoved, 0);
            }
            continue;
        }
        if (!dragged) {
            const int2 delta = zox_getv(e, DraggingDelta);
            const int travelled = zox_getv(e, PanMoved) + abs(delta.x) + abs(delta.y);
            zox_setv(e, PanMoved, travelled);
            if (travelled < nodegraph_drag_least) {
                continue;
            }
            zox_set_link(world, window, NodegraphDragLink, e);
        }
        const entity of = nodegraph_drag_of(world, e);
        if (of && zox_has(of, NodeVariable)) {
            nodegraph_drag_copy(world, zox_get_parent(world, list), e, pointer);
        } else if (zox_has(e, DragStays)) {
            nodegraph_drag_wire(world, list, e, pointer);
        } else if (zox_get_parent(world, e) == list) {
            zox_add(list, ListPositionDirty);
        }
    }
}

// a search typed in: the create menu's items, or the variables' rows, with it in their names
static void nodegraph_search_typed(ecs* world, entity field) {
    const entity window = zox_get_parent_by_id(world, field, zox_id(NodegraphUI));
    if (!window) {
        return;
    }
    char* text = input_field_value(world, field);
    for (char* c = text; *c; c++) {
        *c = tolower(*c);
    }
    const entity list = zox_get_parent(world, field);
    if (zox_has(field, NodegraphVariables)) {
        nodegraph_variables_search(world, window, text);
    } else {
        entity_array_d* items = zox_children_collect(world, list, zox_id(NodegraphMenuKind));
        for (size_t i = 0; i < items->size; i++) {
            zox_delete(items->data[i]);
        }
        dispose_entity_array_d(items);
        nodegraph_create_items(world, list, zox_getv(window, Target), zox_get_link(world, field, NodegraphDropLink),
            zox_getv(field, NodegraphPlace), text);
        delay_event(world, &nodegraph_window_apply_delayed, window, 0);     // at the view's zoom, as a redraw's are
    }
    free(text);
}

static void nodegraph_search_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        if (it->entities[i] == input_field_focus) {
            nodegraph_search_typed(world, it->entities[i]);
        }
    }
}

// Enter picks the menu's first item
static void nodegraph_search_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, TextInputSubmitted);
        const entity list = zox_get_parent(world, e);
        const byte variables = zox_has(e, NodegraphVariables);
        const entity items = variables ? nodegraph_variables_list(world, list) : list;
        const entity item = !items ? 0 :
            zox_get_child_by_id(world, items, variables ? zox_id(NodegraphSearchFirst) : zox_id(NodegraphMenuKind));
        if (item) {
            on_element_clicked(world, zox_valid(local_keyboard) ? zox_get_parent(world, local_keyboard) : 0, item);
        }
    }
}
