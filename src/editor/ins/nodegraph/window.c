static int3 nodegraph_window_looks(ecs* world, entity list) {
    return (int3) { zox_getv(list, ListScrollX), zox_getv(list, ListScrollY), (int) roundf(zox_getv(list, ListZoom) * 100) };
}

// what a fit set, read a frame on: in a system its sets wait
static void nodegraph_window_fitted_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (list && zox_has(window, NodegraphFitted)) {
        zox_setv(window, NodegraphFitted, nodegraph_window_looks(world, list));
    }
}

// where a part is at zoom 1: one just spawned is there, one that's kept is at the view's zoom
static byte nodegraph_window_base(ecs* world, entity e, int4* at) {
    const PanBase* base = zox_get(e, PanBase);
    const LayoutLinePoints* line = zox_get(e, LayoutLinePoints);
    const LayoutPosition* position = zox_get(e, LayoutPosition);
    const LayoutSize* size = zox_get(e, LayoutSize);
    if (base) {
        *at = base->value;
    } else if (line) {
        *at = (int4) { line->start.x, line->start.y, line->end.x, line->end.y };
    } else if (position && size) {
        *at = (int4) { position->value.x, position->value.y, size->value.x, size->value.y };
    } else {
        return 0;
    }
    return 1;
}

// zoomed out to fit it all (to half at least), a frame after its panels spawned (their zoom 1 places readable)
void nodegraph_window_fit_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (!list) {
        return;
    }
    int2 low = int2_zero, high = int2_zero;
    iter children = zox_children(world, list);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (zox_has(child, PanGridPeriod)) {
                continue;
            }
            int4 base;
            if (!nodegraph_window_base(world, child, &base)) {
                continue;
            }
            if (zox_has(child, LayoutLinePoints)) {
                low = (int2) { int_min(low.x, int_min(base.x, base.z) - 12), int_min(low.y, int_min(base.y, base.w) - 12) };
                high = (int2) { int_max(high.x, int_max(base.x, base.z) + 12), int_max(high.y, int_max(base.y, base.w) + 12) };
                continue;
            }
            const int2 p = { base.x, base.y };
            const int2 pad = { base.z / 2 + 12, base.w / 2 + 12 };
            low = (int2) { int_min(low.x, p.x - pad.x), int_min(low.y, p.y - pad.y) };
            high = (int2) { int_max(high.x, p.x + pad.x), int_max(high.y, p.y + pad.y) };
        }
    }
    // beside the variables' panel
    int2 size = zox_getv(list, LayoutSize);
    const int panel = zox_has(window, NodegraphCapture) || zox_has(window, NodegraphVariablesHidden) ||
        !zox_has(zox_getv(window, Target), NodeGraph) ? 0 : nodegraph_variables_width + 2 * nodegraph_variables_margin;
    size.x = int_max(1, size.x - panel);
    const int2 extent = { int_max(1, high.x - low.x), int_max(1, high.y - low.y) };
    // no smaller than half: smaller is unreadable, pan to the rest
    const float zoom = fmaxf(0.5f, fminf(1, fminf(size.x / (float) extent.x, size.y / (float) extent.y)));
    pan_view_set_zoom(world, list, zoom);
    // centred on it all (after the zoom: its scroll is set last)
    const int2 middle = { (low.x + high.x) / 2, (low.y + high.y) / 2 };
    zox_setv(list, ListScrollX, (int) roundf(middle.x * zoom) - panel / 2);
    zox_setv(list, ListScrollY, (int) roundf(-middle.y * zoom));
    delay_event(world, &nodegraph_window_fitted_delayed, window, 0);
    zox_add(list, ListPositionDirty);
}

// its panels a frame on: spawned from a click (a system's, deferred) its list's components can't be read yet, as the
//  inspector's rows (inspector_dirty_delayed)
void nodegraph_window_fill_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (list) {
        if (zox_has(window, NodegraphCapture)) {
            const entity canvas = zox_get_parent_by_id(world, window, zox_id(Canvas));
            const entity bar = zox_get_child_by_id(world, canvas, zox_id(Menubar));
            const entity header = zox_get_child_by_id(world, window, zox_id(Header));
            if (bar) {
                set_children_render_disabled(world, bar, 1);
            }
            if (header) {
                set_children_render_disabled(world, header, 1);
            }
        }
        const entity scrollview = zox_get_link(world, window, ScrollviewLink);
        entity_array_d* bars = zox_children_collect(world, scrollview, zox_id(Scrollbar));
        entity_array_d* horizontal = zox_children_collect(world, scrollview, zox_id(HorizontalScrollbar));
        for (size_t i = 0; i < bars->size; i++) {
            zox_delete(bars->data[i]);
        }
        dispose_entity_array_d(bars);
        for (size_t i = 0; i < horizontal->size; i++) {
            zox_delete(horizontal->data[i]);
        }
        dispose_entity_array_d(horizontal);
        if (!zox_get_child_by_id(world, list, zox_id(PanGridPeriod))) {
            spawn_pan_grid(world, list);
        }
        fill_nodegraph_view(world, list, zox_getv(window, Target));
        delay_event(world, &nodegraph_window_fit_delayed, window, 0);
        zox_add(window, Dirty);     // laid out again, its header's icon and buttons there now: its title fits between
    }
}

// its places at its zoom a frame on, once its new panels' zoom 1 places are readable
// NodegraphRedraw: a redraw pending, or drawn and its panels being placed (a frame, then one for them to be read)
enum {
    nodegraph_redraw_pending = 1,
    nodegraph_redraw_placing
};

static void nodegraph_window_placed_delayed(ecs* world, entity window) {
    if (zox_valid(window) && zox_getv(window, NodegraphRedraw) == nodegraph_redraw_placing) {
        zox_setm(window, NodegraphRedraw, 0);
        // what was dragged may still be there: pressed next it's a click again. Not as it's let go, its click comes after
        const entity dragged = zox_get_link(world, window, NodegraphDragLink);
        if (zox_valid(dragged) && !zox_getv(dragged, DraggableState)) {
            zox_unlink(world, window, NodegraphDragLink, dragged);
        }
    }
}

static void nodegraph_window_zoomed_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (list) {
        pan_view_apply(world, list);
        delay_event(world, &nodegraph_window_placed_delayed, window, 0);
    }
}

void nodegraph_window_apply_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (list) {
        // edited by lines, and looked at as it was fitted: fitted again, while its new panels are at zoom 1
        if (zox_has(window, NodegraphFollow) && !zox_get_child_by_id(world, list, zox_id(NodegraphMenuKind))) {
            if (int3_equals(zox_getv(window, NodegraphFitted), nodegraph_window_looks(world, list))) {
                nodegraph_window_fit_delayed(world, window);
                delay_event(world, &nodegraph_window_zoomed_delayed, window, 0);    // at the zoom it chose, read then
                return;
            }
            zox_remove(window, NodegraphFollow);
        }
        pan_view_apply(world, list);
        delay_event(world, &nodegraph_window_placed_delayed, window, 0);
    }
}

// the graph drawn again, its pan and zoom kept, and what of it is the same. A brain's is all made again
void nodegraph_window_redraw(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (!list) {
        return;
    }
    if (zox_has(zox_getv(window, Target), Brain)) {
        clear_editor_list(world, list);
    }
    fill_nodegraph_view(world, list, zox_getv(window, Target));
    zox_setm(window, NodegraphRedraw, nodegraph_redraw_placing);
    delay_event(world, &nodegraph_window_apply_delayed, window, 0);
}

// something of its view held by a pointer: a redraw would take it out of the hand, a press's click or drag lost
static byte nodegraph_window_held(ecs* world, entity window) {
    const entity list = get_editor_window_list(world, window);
    byte held = 0;
    for (int of = 0; of < 2 && list && !held; of++) {   // the view's own, then the variables' panel's
        const entity holder = of ? nodegraph_variables_list(world, zox_get_parent(world, list)) : list;
        if (!holder) {
            continue;
        }
        entity_array_d* children = zox_children_collect(world, holder, zox_id(NodegraphDrag));
        for (size_t i = 0; i < children->size && !held; i++) {
            held = zox_getv(children->data[i], DraggableState) != 0;
        }
        dispose_entity_array_d(children);
    }
    return held;
}

static void nodegraph_window_redraw_pending(ecs* world, entity window) {
    if (!zox_valid(window) || zox_getv(window, NodegraphRedraw) != nodegraph_redraw_pending) {
        return;
    }
    if (nodegraph_window_held(world, window)) {
        delay_event(world, &nodegraph_window_redraw_pending, window, 0);
        return;
    }
    zox_setm(window, NodegraphRedraw, 0);
    nodegraph_window_redraw(world, window);
}

// redrawn a frame after an edit, what it made can be read then; once for a frame's requests (two redraws in a frame
//  both cleared the list before the first's panels landed: each twice, a click on one lost, tst editor_playtest)
void nodegraph_window_refresh(ecs* world, entity window) {
    if (!zox_valid(window) || zox_getv(window, NodegraphRedraw) == nodegraph_redraw_pending) {
        return;
    }
    zox_setm(window, NodegraphRedraw, nodegraph_redraw_pending);
    delay_event(world, &nodegraph_window_redraw_pending, window, 0);
}

// the canvas's nodegraph window, 0 if none
entity get_canvas_nodegraph_window(ecs* world, entity canvas) {
    const entity window = zox_get_child_by_id(world, canvas, zox_id(NodegraphUI));
    return zox_valid(window) ? window : 0;
}

// a window over the game view showing graph (any graph, or a node in one), the canvas's last one replaced
static entity spawn_nodegraph_window_mode(ecs* world, entity canvas, entity graph, entity preview, lint seed, byte capture) {
    const entity root = get_nodegraph_root(world, graph);
    if (!root) {
        return 0;
    }
    const entity old = get_canvas_nodegraph_window(world, canvas);
    if (old) {
        zox_delete(old);
    }
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    char title[96];
    char name[64];
    get_editor_entity_label(world, root, name, sizeof(name));
    const byte brain = zox_has(root, Brain);
    snprintf(title, sizeof(title), "%s %s", brain ? "Brain" : "Nodegraph", brain ? "" : name);
    const entity4 e4 = spawn_editor_window(world, prefab_nodegraph_window, canvas, title, float2_half,
        capture ? int2_sub(canvas_size, int2_single(16)) :
            (int2) { canvas_size.x * 3 / 5, canvas_size.y * 3 / 5 }, nodegraph_view_font, editor_icon_nodegraph);
    zox_remove(e4.x, Docked);   // over the game view, not a side's dock (a tab once docks stack)
    zox_setv(e4.x, Target, root);
    zox_setv(e4.x, NodegraphPreviewSeed, seed);
    zox_setv(e4.x, NodegraphPreviewPending, 0);
    make_list_pannable(world, e4.w);
    zox_add(e4.w, NodegraphView);
    if (canvas_size.x * 3 / 5 < 3 * nodegraph_variables_width) {
        zox_add(e4.x, NodegraphVariablesHidden);    // no room for it and a graph beside it till it's opened
    }
    if (capture) {
        zox_add(e4.x, NodegraphCapture);
        // its body is as big as its graph, 200 million pixels of a long one: a small flat colour stretched, not a frame drawn that size
        zox_remove(e4.z, FixToLayout);
        zox_remove(e4.z, TextureMask);
        set_texture_graph(world, e4.z, texture_graph_fill);
        zox_setv(e4.z, TextureSize, int2_single(16));
        if (preview) {
            zox_link(world, e4.x, NodegraphPreviewLink, preview);
            zox_set_parent_non_fragment(world, preview, e4.x);
        }
    } else if (!brain) {
        delay_event(world, &nodegraph_prepare_preview_delayed, e4.x, 0.1);
        zox_setv(e4.x, NodegraphPreviewPending, nodegraph_preview_queued);
    }
    if (brain) {
        brain_view_opened(world, e4.x, root);
    }
    delay_event(world, &nodegraph_window_fill_delayed, e4.x, 0);
    return e4.x;
}

entity spawn_nodegraph_window_preview(ecs* world, entity canvas, entity graph, entity preview, lint seed) {
    return spawn_nodegraph_window_mode(world, canvas, graph, preview, seed, preview != 0);
}

entity spawn_nodegraph_window(ecs* world, entity canvas, entity graph) {
    return spawn_nodegraph_window_preview(world, canvas, graph, 0, 666);
}

// opens on the clicked row's canvas (a player's CanvasLink can be another, i.e. a module build's fixture canvas)
void button_event_open_nodegraph(ecs* world, ClickEventData event) {
    const entity canvas = zox_get_parent_by_id(world, event.clicked, zox_id(Canvas));
    if (zox_valid(canvas) && zox_has(event.clicked, Target)) {
        spawn_nodegraph_window(world, canvas, zox_getv(event.clicked, Target));
    }
}
