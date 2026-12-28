// a stack's window laid out or let go of somewhere: the ones behind it are there too, for when their tab is picked or it closes
static void dock_stack_dirty_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_has(e, DockBehind)) {
            entity_array_d* windows = dock_stack_windows(world, e);
            dock_stack_place(world, windows, e, e);
            dispose_entity_array_d(windows);
        }
    }
}

// a window's strip across its top
void dock_stack_strip_layout(ecs* world, entity window, int width) {
    const entity strip = zox_has(window, DockStacked) ? dock_tabs_strip(world, window) : 0;
    if (!strip) {
        return;
    }
    dock_layout(world, strip, (int2) { 0, -dock_tabs_height / 2 }, (int2) { width, dock_tabs_height });
    zox_add(strip, LayoutSizeDirty);
    dock_tab_buttons_layout(world, strip, width);
}

// one closed or left: its tab goes from this one's strip; the last of them shows if it was the one seen; alone, its strip goes
static void dock_stack_tidy(ecs* world, entity e) {
    const entity strip = dock_tabs_strip(world, e);
    entity_array_d* buttons = zox_children_collect(world, strip, zox_id(DockTabButton));
    const int width = zox_getv(e, LayoutSize).x;
    byte changed = zox_getv(strip, LayoutSize).x != width;      // new
    for (size_t i = 0; i < buttons->size; i++) {
        const entity content = zox_get_link(world, buttons->data[i], DockTabLink);
        if (!zox_valid(content) || !zox_has(content, DockStacked)) {
            zox_delete(buttons->data[i]);
            changed = 1;
        }
    }
    dispose_entity_array_d(buttons);
    entity_array_d* windows = dock_stack_windows(world, e);
    if (dock_stack_shown(world, windows) == e) {
        if (zox_has(e, DockBehind)) {
            dock_stack_show(world, windows, e, e);
        } else if (changed) {
            zox_add(e, Dirty);
        } else {
            dock_tab_buttons_layout(world, strip, width);
        }
    }
    if (windows->size < 2) {
        zox_delete(strip);
        zox_remove(e, DockStacked);
        zox_add(e, Dirty);
    }
    dispose_entity_array_d(windows);
}

static void dock_stacks_tidy(ecs* world, entity canvas) {
    entity_array_d* stacked = zox_children_collect(world, canvas, zox_id(DockStacked));
    for (size_t i = 0; i < stacked->size; i++) {
        dock_stack_tidy(world, stacked->data[i]);
    }
    dispose_entity_array_d(stacked);
}

// a pointer's point in canvas pixels from its low corner
static int2 dock_canvas_point(ecs* world, entity canvas, const CanvasViewport* viewport, int2 point) {
    const int2 size = zox_getv(canvas, LayoutSize);
    return (int2) { (point.x - viewport->position.x) * size.x / int_max(1, viewport->size.x),
                    (point.y - viewport->position.y) * size.y / int_max(1, viewport->size.y) };
}

// where a window's tabs are or would be: its strip and header. Its middle, from its own anchor as its position is
static void dock_header_zone(ecs* world, entity window, int2* position, int2* size) {
    *size = zox_getv(window, LayoutSize);
    *position = zox_getv(window, LayoutPosition);
    const int height = zox_getv(zox_get_link(world, window, DockDragLink), LayoutSize).y + zox_has(window, DockStacked) * dock_tabs_height;
    position->y += size->y / 2 - height / 2;
    size->y = height;
}

static byte dock_rect_has(ecs* world, entity canvas, entity window, int2 position, int2 size, int2 point) {
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    const float2 anchor = zox_getv(window, Anchor);
    const int2 off = { point.x - (int) (anchor.x * canvas_size.x) - position.x, point.y - (int) (anchor.y * canvas_size.y) - position.y };
    return abs(off.x) * 2 <= size.x && abs(off.y) * 2 <= size.y;
}

// the window whose header is at point (canvas pixels), 0 if there's none or another is over it; not the one dragged. The
//  canvas for the strip over its view, or the header of a window under that
static entity dock_header_at(ecs* world, entity canvas, entity dragged, int2 point) {
    const entity strip = dock_tabs_strip(world, canvas);
    if (strip && dock_rect_has(world, canvas, strip, zox_getv(strip, LayoutPosition), zox_getv(strip, LayoutSize), point)) {
        return canvas;
    }
    entity_array_d* windows = zox_children_collect(world, canvas, zox_id(LayoutPosition));
    entity top = 0;
    for (size_t i = 0; i < windows->size; i++) {
        const entity e = windows->data[i];
        if (e != dragged && zox_valid(zox_get_link(world, e, DockDragLink)) && !zox_has(e, DockBehind) && !zox_has(e, Invisible) &&
            !zox_has(e, UIClosing) && dock_rect_has(world, canvas, e, zox_getv(e, LayoutPosition), zox_getv(e, LayoutSize), point) &&
            (!top || zox_getv(e, Layer) > zox_getv(top, Layer))) {
            top = e;
        }
    }
    dispose_entity_array_d(windows);
    int2 position, size;
    if (top) {
        dock_header_zone(world, top, &position, &size);
    }
    return !top || !dock_rect_has(world, canvas, top, position, size, point) ? 0 : zox_has(top, DockTab) ? canvas : top;
}

static void dock_show_tab_preview(ecs* world, entity canvas, entity drag, entity target) {
    if (target == canvas) {
        const entity strip = dock_tabs_strip(world, canvas);
        dock_preview_place(world, canvas, drag, float2_half, zox_getv(strip, LayoutPosition), zox_getv(strip, LayoutSize));
        return;
    }
    int2 position, size;
    dock_header_zone(world, target, &position, &size);
    dock_preview_place(world, canvas, drag, zox_getv(target, Anchor), position, size);
}

// a stack's tab dragged: off its strip its window floats, dragged on by its header
static void dock_tab_drag(ecs* world, entity canvas, const CanvasViewport* viewport, entity button, entity pointer) {
    const entity strip = zox_get_parent(world, button);
    const entity window = zox_get_link(world, button, DockTabLink);
    if (!zox_valid(window) || (!zox_has(window, DockStacked) && !zox_has(window, DockTab))) {
        return;     // off already
    }
    const int2 point = zox_getv(pointer, ZevicePointerPosition);
    if (is_in_pointer_bounds(get_element_pointer_bounds(world, viewport, strip, zox_getv(strip, Position2), zox_getv(strip, LayoutSize)), point)) {
        return;
    }
    const entity header = zox_get_link(world, window, DockDragLink);
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    const int2 size = zox_has(window, Docked) ? dock_float_size(canvas_size) : zox_getv(window, LayoutSize);
    const int2 at = dock_canvas_point(world, canvas, viewport, point);
    dock_tab_leave(world, window);
    zox_setv(window, LayoutSize, size);
    dock_float(world, window, float2_half, (int2) { at.x - canvas_size.x / 2,
        at.y - canvas_size.y / 2 - size.y / 2 + zox_getv(header, LayoutSize).y / 2 });
    zox_setv(canvas, WindowToTop, window);
    zox_set_link(world, header, ZeviceLink, pointer);
    set_element_dragged(world, zox_get_link(world, button, DraggerLink), header, zox_getv(button, DraggableState));
}
