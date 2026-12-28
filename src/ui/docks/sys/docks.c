// a window docked in the middle as it spawned: its tab's its header's name, there the frame after
static void dock_middle_opened(ecs* world, entity window) {
    const entity canvas = zox_valid(window) ? zox_get_parent(world, window) : 0;
    if (canvas && zox_has(window, Docked) && !zox_has(window, DockTab)) {
        dock_middle_join(world, canvas, window);
    }
}

static void dock_added_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity canvas = zox_get_parent(world, e);
        if (zox_valid(canvas) && zox_has(canvas, Canvas)) {
            // one of a stack docks where another of it is (dock_stack_show)
            const entity occupied = zox_has(e, DockStacked) ? 0 : dock_at(docks_find_except(world, canvas, e), zox_getv(e, Anchor));
            if (occupied) {
                dock_undock_stack(world, occupied);
            }
            zox_remove(e, BoundToParent);
            zox_remove(e, LayoutConstraints);
            if (float2_equals(zox_getv(e, Anchor), float2_half) && !zox_has(e, DockTab)) {
                delay_event(world, &dock_middle_opened, e, 0);
            }
            zox_add(e, Dirty);
            zox_add(canvas, Dirty);
        }
    }
}

static void dock_removed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity canvas = zox_get_parent(world, it->entities[i]);
        if (zox_valid(canvas) && zox_has(canvas, Canvas)) {
            zox_add(canvas, Dirty);
        }
    }
}

static void dock_dirty_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity canvas = zox_get_parent(world, e);
        if (!zox_valid(canvas) || !zox_has(canvas, Canvas)) {
            continue;
        }
        zox_add(e, LayoutSizeDirty);
        zox_add(canvas, Dirty);
    }
}

// a resize handle of its own (DragResizes: a dock's, or a window's inner edge) is being dragged
static byte dock_is_resizing(ecs* world, entity element) {
    if (!element) {
        return 0;
    }
    byte resizing = 0;
    iter it = zox_children(world, element);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !resizing; i++) {
            resizing = zox_has(it.entities[i], DragResizes) && zox_getv(it.entities[i], DraggableState);
        }
    }
    return resizing;
}

static void dock_viewport(ecs* world, entity canvas, byte has_docks, float4 cell) {
    if (!has_docks && !zox_has(canvas, DockViewport)) {
        return;
    }
    const entity player = zox_get_link(world, canvas, PlayerLink);
    const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
    if (!zox_valid(camera)) {
        return;
    }
    if (players_playing > 1 || main_cameras_count > 1) {
        zox_remove(canvas, DockViewport);
        return;
    }
    if (has_docks) {
        zox_add(canvas, DockViewport);
    } else {
        zox_remove(canvas, DockViewport);
    }
    if (!float4_equals(zox_getv(camera, ScreenToCanvas), cell)) {
        zox_setv(camera, ScreenToCanvas, cell);
        const entity app = zox_get_link(world, canvas, AppLink);
        if (zox_valid(app)) {
            camera_viewport_place(world, camera, zox_getv(app, WindowSize), cell);
        }
    }
}

static void docks_layout_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity canvas = it->entities[i];
        const int2 size = zox_getv(canvas, LayoutSize);
        if (size.x <= 0 || size.y <= 0) {
            continue;
        }
        dock_stacks_tidy(world, canvas);
        const entity4 docks = docks_find(world, canvas);
        int left = docks.x ? zox_getv(docks.x, LayoutSize).x : 0;
        int right = docks.y ? zox_getv(docks.y, LayoutSize).x : 0;
        int bottom = docks.z ? zox_getv(docks.z, LayoutSize).y : 0;
        const int width_limit = dock_limit(size.x);
        if (dock_is_resizing(world, docks.x)) {
            const int limit = int_max(0, width_limit - right);
            left = int_clamp(left, int_min(120, limit), limit);
        } else if (dock_is_resizing(world, docks.y)) {
            const int limit = int_max(0, width_limit - left);
            right = int_clamp(right, int_min(120, limit), limit);
        }
        left = int_max(0, left);
        right = int_max(0, right);
        if (left + right > width_limit) {
            left = (int) ((double) left * width_limit / (left + right));
            right = width_limit - left;
        }
        const int top = docks.w ? int_clamp(zox_getv(docks.w, LayoutSize).y, 0, size.y) : 0;
        const int below = size.y - top;
        const int side_y = below / 2 - size.y / 2;
        const int height_limit = dock_limit(below);
        const int bottom_min = dock_is_resizing(world, docks.z) ? int_min(120, height_limit) : 0;
        bottom = int_clamp(bottom, bottom_min, height_limit);
        const int middle = size.x - left - right;
        const entity sides[] = { docks.x, docks.y, docks.z, docks.w };
        const float2 anchors[] = { dock_left, dock_right, dock_bottom, dock_top };
        const int2 sizes[] = { { left, below }, { right, below }, { middle, bottom }, { size.x, top } };
        const int2 positions[] = {
            { left / 2, side_y }, { right / 2 - right, side_y },
            { left + middle / 2 - size.x / 2, bottom / 2 }, { 0, top / 2 - top }
        };
        for (int j = 0; j < 4; j++) {
            const entity element = sides[j];
            if (!element) {
                continue;
            }
            dock_layout(world, element, positions[j], sizes[j]);
            dock_hold(world, element);
            dock_resize_handle(world, element, anchors[j], sizes[j]);
        }
        const int2 room = { middle, below - bottom };
        const int tabs = dock_tabs_layout(world, canvas,
            (int2) { left + room.x / 2 - size.x / 2, bottom + room.y / 2 - size.y / 2 }, room);
        const float4 cell = { middle / (float) size.x, (room.y - tabs) / (float) size.y,
                              left / (float) size.x, bottom / (float) size.y };
        dock_viewport(world, canvas, docks.x || docks.y || docks.z || docks.w || tabs, cell);
    }
}

// where something of size rect goes docked at anchor beside the others: its size there, returns its position
static int2 dock_fit(ecs* world, entity canvas, entity4 docks, float2 anchor, int2* fitted) {
    const int2 size = zox_getv(canvas, LayoutSize);
    int2 rect = *fitted;
    const int left = docks.x ? zox_getv(docks.x, LayoutSize).x : 0;
    const int right = docks.y ? zox_getv(docks.y, LayoutSize).x : 0;
    const int top = docks.w ? zox_getv(docks.w, LayoutSize).y : 0;
    const int below = size.y - top;
    int2 position = { 0, 0 };
    if (anchor.y == 0) {
        rect.x = size.x - left - right;
        rect.y = int_min(rect.y, dock_limit(below));
        position = (int2) { left + rect.x / 2 - size.x / 2, rect.y / 2 };
    } else if (anchor.y == 1) {
        rect.x = size.x;
        rect.y = int_clamp(rect.y, 0, size.y);
        position.y = rect.y / 2 - rect.y;
    } else {
        const int other = anchor.x == 0 ? right : left;
        const int limit = dock_limit(size.x);
        if (rect.x + other > limit) {
            rect.x = (int) ((double) rect.x * limit / (rect.x + other));
        }
        rect.y = below;
        position.y = below / 2 - size.y / 2;
        position.x = anchor.x == 0 ? rect.x / 2 : rect.x / 2 - rect.x;
    }
    *fitted = rect;
    return position;
}

static void dock_show_preview(ecs* world, entity canvas, entity drag, entity4 docks, float2 anchor) {
    const entity occupied = dock_at(docks, anchor);
    int2 rect = occupied ? zox_getv(occupied, LayoutSize) : dock_default_size(zox_getv(canvas, LayoutSize), anchor);
    const int2 position = dock_fit(world, canvas, docks, anchor, &rect);
    dock_preview_place(world, canvas, drag, anchor, position, rect);
}

static void dock_drag_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const byte is_tab = zox_has(e, DockTabButton);
        const entity element = zox_get_link(world, e, DraggedLink);
        if (!is_tab && (!zox_valid(element) || zox_get_link(world, element, DockDragLink) != e || zox_has(element, Docked))) {
            continue;
        }
        const entity canvas = is_tab ? zox_get_parent_by_id(world, e, zox_id(Canvas)) : zox_get_parent(world, element);
        const entity pointer = zox_get_link(world, e, ZeviceLink);
        if (!zox_valid(canvas) || !zox_has(canvas, Canvas) || !zox_valid(pointer) || !zox_has(pointer, ZevicePointer) ||
            !zox_has(pointer, ZevicePointerPosition)) {
            continue;
        }
        const byte dragging = zox_getv(e, DraggableState);
        const byte released = !dragging && devices_get_released_this_frame(zox_getv(pointer, ZevicePointer));
        const int2 point = zox_getv(pointer, ZevicePointerPosition);
        CanvasViewport viewport;
        const byte on_canvas = get_canvas_viewport(world, canvas, &viewport) && is_in_canvas_viewport(&viewport, point);
        if (is_tab) {
            if (released) {
                zox_add(zox_get_parent(world, zox_get_parent(world, e)), Dirty);    // back in its row
            } else if (dragging && on_canvas) {
                dock_tab_drag(world, canvas, &viewport, e, pointer);
            }
            continue;
        }
        // a window's header first, then the canvas's edges
        const entity target = on_canvas ? dock_header_at(world, canvas, element, dock_canvas_point(world, canvas, &viewport, point)) : 0;
        const float2* side = NULL;
        if (on_canvas && !target) {
            if (point.x - viewport.position.x <= 32) {
                side = &dock_left;
            } else if (viewport.position.x + viewport.size.x - point.x <= 32) {
                side = &dock_right;
            } else if (point.y - viewport.position.y <= 32) {
                side = &dock_bottom;
            } else if (viewport.position.y + viewport.size.y - point.y <= 32) {
                side = &dock_top;
            }
        }
        if (!dragging || (!side && !target)) {
            dock_hide_preview(world, canvas, e);
        }
        if (released && !side && !target && zox_has(element, DockStacked)) {
            zox_add(element, Dirty);    // the ones behind it come along
        }
        if ((!side && !target) || (!dragging && !released)) {
            continue;
        }
        if (target) {
            if (dragging) {
                dock_show_tab_preview(world, canvas, e, target);
            } else if (target == canvas) {
                dock_middle_join(world, canvas, element);
            } else {
                dock_stack_join(world, target, element);
            }
            continue;
        }
        const entity4 docks = docks_find(world, canvas);
        if (dragging) {
            dock_show_preview(world, canvas, e, docks, *side);
        } else {
            const entity occupied = dock_at(docks, *side);
            if (occupied) {
                dock_float(world, occupied, zox_getv(element, Anchor), zox_getv(element, LayoutPosition));
                zox_setv(canvas, WindowToTop, occupied);
            }
            // the size it'll have: it's laid out once in the change, sized again by docks_layout_event its insides kept this one
            int2 size = dock_default_size(zox_getv(canvas, LayoutSize), *side);
            dock_fit(world, canvas, docks, *side, &size);
            dock_attach(world, element, *side, size);
        }
    }
}
