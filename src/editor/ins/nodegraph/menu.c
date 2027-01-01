// a loaded graph shown in a new window a frame on (loaded in a click, it's whole on the merge), owned by it: closing
//  the window lets it go
void nodegraph_open_loaded_delayed(ecs* world, entity graph) {
    const entity canvas = get_editor_canvas(world);
    const entity window = canvas && zox_valid(graph) ? spawn_nodegraph_window(world, canvas, graph) : 0;
    if (window) {
        zox_set_parent_non_fragment(world, graph, window);
    }
}

// a graph's file: res/graphs/<its name>.graph (graphs are data, beside the game's other resources); a new string
char* nodegraph_file(ecs* world, entity graph) {
    char* folder = join_paths(resources_path, "graphs");
    create_new_directory(folder);
    char name[96];
    get_editor_entity_label(world, graph, name, sizeof(name) - 6);
    strcat(name, ".graph");
    char* path = join_paths(folder, name);
    free(folder);
    return path;
}

// the windows showing a graph drawn again, its preview run again if what changed is in it: an edit made in none of them
//  - follow: kept fitted to it, whoever edits it can't see the window
void nodegraph_show_edit(ecs* world, entity graph, byte regenerate, byte follow) {
    entity_array_d* windows = zox_each_collect(world, zox_id(NodegraphUI));
    for (size_t i = 0; i < windows->size; i++) {
        const entity window = windows->data[i];
        if (!zox_is_prefab(window) && zox_has(window, Target) && zox_getv(window, Target) == graph) {
            if (follow) {
                zox_add(window, NodegraphFollow);
            }
            if (regenerate) {
                nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
            }
            nodegraph_window_refresh(world, window);
        }
    }
    dispose_entity_array_d(windows);
}

// what a wire dropped on the view made, wired to where the wire was from: the first of its pins that takes it
static void nodegraph_wire_dropped(ecs* world, entity made) {
    const entity pin = zox_valid(made) ? zox_get_link(world, made, NodegraphDropLink) : 0;
    if (!zox_valid(pin)) {
        return;
    }
    zox_unlink(world, made, NodegraphDropLink, pin);
    if (zox_has(pin, NodeInput) && zox_has(made, VariableReference)) {
        nodegraph_wire(world, pin, made);
    } else if (!zox_has(pin, Node)) {
        const byte input = zox_has(pin, NodeInput);
        entity_array_d* pins = zox_children_collect(world, made, input ? zox_id(NodeOutput) : zox_id(NodeInput));
        for (size_t i = 0; i < pins->size; i++) {
            if (input ? nodegraph_wire(world, pin, pins->data[i]) : nodegraph_wire(world, pins->data[i], pin)) {
                break;
            }
        }
        dispose_entity_array_d(pins);
    }
    nodegraph_show_edit(world, get_nodegraph_root(world, made), 1, 0);
}

// first it's put after the node the wire is from: an output is only read by what runs after it
static void nodegraph_follow_dropped(ecs* world, entity made) {
    const entity pin = zox_valid(made) ? zox_get_link(world, made, NodegraphDropLink) : 0;
    if (!zox_valid(pin)) {
        return;
    }
    if (zox_has(made, Node) && (zox_has(pin, Node) || zox_has(pin, NodeOutput))) {
        nodegraph_change_execution(world, get_nodegraph_root(world, made), zox_has(pin, Node) ? pin : zox_get_parent(world, pin), made);
    }
    delay_event(world, &nodegraph_wire_dropped, made, 0);
}

// a menu item: create a variable (a box's size, 8 a side) or a registered kind's node (in the graph, not linked yet),
//  delete what was clicked on, the preview's next seed, or fold its steps away
void button_event_nodegraph_create(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity graph = window ? zox_getv(window, Target) : 0;
    if (!zox_valid(graph) || !zox_has(graph, NodeGraph)) {
        return;
    }
    const byte kind = zox_getv(event.clicked, NodegraphMenuKind);
    if (kind == nodegraph_menu_steps) {
        if (zox_has(window, NodegraphStepsHidden)) {
            zox_remove(window, NodegraphStepsHidden);
        } else {
            zox_add(window, NodegraphStepsHidden);
        }
        nodegraph_window_refresh(world, window);
        return;
    }
    if (kind == nodegraph_menu_save || kind == nodegraph_menu_open) {
        char* path = nodegraph_file(world, graph);
        if (kind == nodegraph_menu_save) {
            save_nodegraph(world, graph, path);
            nodegraph_window_refresh(world, window);
        } else {
            const entity loaded = load_nodegraph(world, 0, path);
            if (loaded) {
                delay_event(world, &nodegraph_open_loaded_delayed, loaded, 0);
            }
        }
        free(path);
        return;
    }
    if (kind == nodegraph_menu_move) {
        zox_set_link(world, window, NodegraphMoveLink, zox_getv(event.clicked, Target));
        nodegraph_window_refresh(world, window);
        return;
    }
    lint seed = zox_getv(window, NodegraphPreviewSeed);
    byte regenerate = 1;
    if (kind == nodegraph_menu_seed) {
        zox_setv(window, NodegraphPreviewSeed, ++seed);
    } else if (kind == nodegraph_menu_disconnect) {
        if (!nodegraph_wire(world, zox_getv(event.clicked, Target), 0)) {
            return;
        }
    } else if (kind == nodegraph_menu_delete) {
        const entity victim = zox_getv(event.clicked, Target);
        regenerate = nodegraph_affects_preview(world, graph, victim);
        nodegraph_remove(world, graph, victim);
    } else if (!kind || (kind >= nodegraph_menu_float3 && kind <= nodegraph_menu_color)) {
        regenerate = 0;
        const entity variable = nodegraph_add_variable(world, graph, kind, NULL);
        if (!variable) {
            return;
        }
        zox_set_link(world, window, NodegraphSourceLink, variable);
        zox_remove(window, NodegraphVariablesAdding);
        zox_link(world, window, Unfolded, variable);
        zox_set_link(world, window, NodegraphNamedLink, variable);
    } else {
        // at the right click or where a wire was dropped: wired once what's made is there
        const int2 at = zox_has(event.clicked, NodegraphPlace) ? zox_getv(event.clicked, NodegraphPlace) : int2_zero;
        regenerate = kind != nodegraph_menu_place && !zox_get_link(world, graph, NodeLink);
        const entity made = kind == nodegraph_menu_place ?
            nodegraph_place_variable(world, graph, zox_getv(event.clicked, Target), at) :
            nodegraph_add_node(world, graph, kind - 1, zox_has(event.clicked, NodegraphPlace) ? &at : NULL);
        if (!made) {
            return;
        }
        const entity dropped = zox_get_link(world, event.clicked, NodegraphDropLink);
        if (dropped) {
            zox_link(world, made, NodegraphDropLink, dropped);
            delay_event(world, &nodegraph_follow_dropped, made, 0);
        }
    }
    if (regenerate) {
        nodegraph_window_preview(world, window, graph, seed);
    }
    nodegraph_window_refresh(world, window);
}

// the node or variable whose panel is at (zoom 1), 0 if none
static entity nodegraph_view_at(ecs* world, entity list, int2 at) {
    iter children = zox_children(world, list);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            const entity socket = zox_has(child, NodegraphExecOutput) ? 0 : zox_get_link(world, child, NodegraphSocketLink);
            const entity target = socket ? socket : zox_has(child, Target) ? zox_getv(child, Target) : 0;
            const PanBase* base = zox_get(child, PanBase);
            if (!base || !zox_valid(target) ||
                !(zox_has(target, Node) || zox_has(target, VariableReference) || brain_view_part(world, target) || zox_has(target, NodeVariable) || zox_has(target, NodeInput)) ||
                zox_has(child, NodegraphValueField) || zox_has(child, NodegraphMenuKind) || zox_has(child, NodegraphSearch) ||
                zox_get_link(world, child, NodegraphPropertyLink)) {
                continue;
            }
            const int4 box = base->value;
            if (abs(at.x - box.x) <= box.z / 2 && abs(at.y - box.y) <= box.w / 2) {
                zox_children_end(children);
                return target;
            }
        }
    }
    return 0;
}

#define nodegraph_menu_width 192
#define nodegraph_menu_layer 14     // over the panels and the variables' panel it opens on

// a menu item, index items from the pointer: down, or up when the pointer's in the view's lower half (it stays inside)
static entity spawn_nodegraph_menu_item(ecs* world, entity list, const char* label, int2 at, int index, byte up,
    byte kind, entity target)
{
    // readable at any zoom: its size fixed, its offsets from the pointer at the view's zoom (PanFixedSize)
    const float zoom = zox_getv(list, ListZoom);
    const int2 size = { nodegraph_menu_width, nodegraph_view_panel.y };
    const int2 viewport = zox_getv(list, LayoutSize);
    const int y = (int) roundf(at.y * zoom) + zox_getv(list, ListScrollY);
    const int x = (int) roundf(at.x * zoom) - zox_getv(list, ListScrollX);
    const int step = size.y + 2;
    const int rows = int_max(1, (viewport.y / 2 + abs(y) - size.y / 2) / step);
    const int column = index / rows, row = index % rows;
    const int2 position = {
        at.x + (int) ((x > 0 ? -1 : 1) * (column * size.x + size.x / 2) / zoom),
        at.y + (int) ((row + up) * step * (up ? 1 : -1) / zoom)
    };
    const entity item = spawn_nodegraph_view_button(world, list, label, position, size,
        nodegraph_view_font, color_white, target, nodegraph_menu_layer);
    zox_add(item, PanFixedSize);
    zox_setv(item, NodegraphPlace, at);     // where a node it makes goes
    zox_setv(item, NodegraphMenuKind, kind);
    zox_setv(item, ClickEvent, ((ClickEvent) { &button_event_nodegraph_create }).value);
    return item;
}

// the create menu's items that have search in their names: what there is to add, and what the graph and its preview do
//  - drop: the pin a wire was dropped from, 0 for a right click's. Then only what can be wired to it
static void nodegraph_create_items(ecs* world, entity list, entity graph, entity drop, int2 at, const char* search) {
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    const byte up = at.y * zox_getv(list, ListZoom) + zox_getv(list, ListScrollY) < 0;    // below the view's middle
    char label[80];
    int index = 1;      // under its search
    // variables are there to be searched for; a wire from an input wants one most
    const byte reads = drop && zox_has(drop, NodeInput);
    if (reads || (!drop && search[0])) {
        entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
        for (size_t i = 0; i < variables->size; i++) {
            const entity variable = variables->data[i];
            get_editor_entity_label(world, variable, label, sizeof(label));
            if (nodegraph_search_match(label, search) && (!reads || nodegraph_pin_takes(world, graph, drop, variable))) {
                const entity item = spawn_nodegraph_menu_item(world, list, label, at, index++, up, nodegraph_menu_place, variable);
                zox_setv(item, OutlineColor, nodegraph_variable_color);
                zox_set_link(world, item, NodegraphDropLink, drop);
            }
        }
        dispose_entity_array_d(variables);
    }
    for (byte i = 0; !drop && i < nodegraph_variable_types_count; i++) {
        snprintf(label, sizeof(label), "+ %s", nodegraph_variable_types[i].name);
        if (nodegraph_search_match(label, search)) {
            spawn_nodegraph_menu_item(world, list, label, at, index++, up, nodegraph_variable_types[i].kind, graph);
        }
    }
    for (byte kind = 1; kind <= node_kinds_count; kind++) {
        const NodeKind definition = node_kinds[kind - 1];
        snprintf(label, sizeof(label), "+ %s", definition.name);
        if ((!definition.graph_type || zox_has_id(graph, definition.graph_type)) && nodegraph_search_match(label, search)) {
            const entity item = spawn_nodegraph_menu_item(world, list, label, at, index++, up, kind, graph);
            zox_set_link(world, item, NodegraphDropLink, drop);
        }
    }
    const byte preview = zox_get_link(world, window, NodegraphPreviewLink) != 0;
    const struct { const char* label; byte kind, shown; } actions[] = {
        { "save graph", nodegraph_menu_save, 1 }, { "open saved", nodegraph_menu_open, 1 },
        { "next seed", nodegraph_menu_seed, preview },
        { zox_has(window, NodegraphStepsHidden) ? "show steps" : "hide steps", nodegraph_menu_steps, preview },
    };
    for (uint i = 0; !drop && i < sizeof(actions) / sizeof(*actions); i++) {
        if (actions[i].shown && nodegraph_search_match(actions[i].label, search)) {
            spawn_nodegraph_menu_item(world, list, actions[i].label, at, index++, up, actions[i].kind, graph);
        }
    }
}

// typed in from the start, once it's there to be
static void nodegraph_search_focus(ecs* world, entity field) {
    if (zox_valid(field)) {
        input_field_set_focus(world, field);
    }
}

// at a right click or a dropped wire, its search over its items
static void nodegraph_create_menu(ecs* world, entity list, entity graph, entity drop, int2 at) {
    const float zoom = zox_getv(list, ListZoom);
    const byte up = at.y * zoom + zox_getv(list, ListScrollY) < 0;
    const int x = (int) roundf(at.x * zoom) - zox_getv(list, ListScrollX);
    const int2 size = { nodegraph_menu_width, nodegraph_view_panel.y };
    const int2 position = { at.x + (int) ((x > 0 ? -1 : 1) * size.x / 2 / zoom),
        at.y + (int) (up * (size.y + 2) / zoom) };
    const entity2 spawned = spawn_styled_panel_field(world, list, "", position, size, nodegraph_view_font);
    const entity field = spawned.x;
    nodegraph_view_layer(world, list, field, nodegraph_menu_layer);
    zox_setv(spawned.y, Layer, zox_getv(list, Layer) + nodegraph_menu_layer + 2);
    zox_add(field, PanFixedSize);
    zox_add(field, NodegraphSearch);
    zox_setv(field, NodegraphPlace, at);
    zox_set_link(world, field, NodegraphDropLink, drop);
    delay_event(world, &nodegraph_search_focus, field, 0);
    nodegraph_create_items(world, list, graph, drop, at, "");
}

// a wire let go over nothing: what it could go to
void nodegraph_drop_menu(ecs* world, entity list, entity pin, int2 at) {
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    nodegraph_window_redraw(world, window);
    nodegraph_create_menu(world, list, zox_getv(window, Target), pin, at);
}

// a right click on the view (eve/_.c, its RightClick): its menu there; on a node or a variable, delete it; else create a
//  variable or each registered kind of node; with a preview, its next seed and its steps folded
void nodegraph_view_menu(ecs* world, entity list, entity player, int2 at) {
    (void) player;
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    const entity graph = window ? zox_getv(window, Target) : 0;
    if (!zox_valid(graph) || !(zox_has(graph, NodeGraph) || zox_has(graph, Brain))) {
        return;
    }
    const entity moving = zox_get_link(world, window, NodegraphMoveLink);
    if (zox_valid(moving)) {
        zox_setv(moving, NodegraphPlace, at);
        zox_unlink(world, window, NodegraphMoveLink, moving);
        nodegraph_window_refresh(world, window);
        return;
    }
    const entity under = nodegraph_view_at(world, list, at);
    nodegraph_window_redraw(world, window);     // an open menu closes, then this one
    char label[80];
    int index = 0;
    const byte up = at.y * zox_getv(list, ListZoom) + zox_getv(list, ListScrollY) < 0;    // below the view's middle
    if (zox_has(graph, Brain)) {
        brain_view_menu(world, list, graph, under, at, up);
        return;
    }
    if (under) {
        if (zox_has(under, NodeInput)) {
            if (zox_get_link(world, under, VariableLink)) {
                spawn_nodegraph_menu_item(world, list, "Disconnect", at, index, up, nodegraph_menu_disconnect, under);
            }
            return;
        }
        char name[64];
        const byte placed = zox_has(under, VariableReference);
        get_editor_entity_label(world, placed ? zox_get_link(world, under, VariableLink) : under, name, sizeof(name));
        snprintf(label, sizeof(label), "%s %s", placed ? "remove" : "delete", name);
        spawn_nodegraph_menu_item(world, list, label, at, index++, up, nodegraph_menu_delete, under);
        if (zox_has(under, Node)) {
            spawn_nodegraph_menu_item(world, list, "Move node", at, index, up, nodegraph_menu_move, under);
        }
        return;
    }
    nodegraph_create_menu(world, list, graph, 0, at);
}
