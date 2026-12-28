// tst: window_stack, a window dropped on another's header docks as a tab of it (docks/fun/stack.c), by the mouse
//  - a preview on the header hovered; dropped, it's the one seen, where the other is; a tab's click swaps them
//  - a tab dragged off floats its window, the other is a window as before
// tst: window_stack_closed, a floating stack moved, then the window seen closed: the other shows where it was, alone
//  - run: bash bsh/tst.sh window_stack
static byte zox_tst_stack_is(ecs* world, entity shown, entity behind) {
    const entity strip = dock_tabs_strip(world, shown);
    return strip && !zox_has(shown, DockBehind) && zox_has(behind, DockBehind) &&
        zox_getv(strip, LayoutSize).x == zox_getv(shown, LayoutSize).x &&
        zox_get_link(world, strip, ActiveLink) == dock_tab_button(world, shown, shown) && dock_tab_button(world, shown, behind);
}

// a window as before: no strip, its header at its top
static byte zox_tst_stack_none(ecs* world, entity window) {
    const entity header = zox_get_link(world, window, DockDragLink);
    return !zox_has(window, DockStacked) && !zox_has(window, DockBehind) && !dock_tabs_strip(world, window) &&
        zox_getv(header, LayoutPosition).y == -zox_getv(header, LayoutSize).y / 2;
}

static byte zox_tst_stack_opened(ecs* world, entity a, entity b) {
    return zox_getv(a, LocalScale1) == 1 && zox_getv(b, LocalScale1) == 1;
}

static byte zox_tst_stack_ready(ecs* world) {
    static int step;
    static entity canvas, floating, docked, header;
    static int2 at, drop;
    zox_tst_step(1.0 / 60);
    zox_tst_progress(step);
    canvas = canvas ? canvas : zox_tst_ui_fixture_canvas(world);
    if (!canvas || zox_has(canvas, Dirty)) {
        return 0;
    }
    const int2 size = zox_getv(canvas, LayoutSize);
    switch (step) {
        case 0:
            zox_defer_begin();
            floating = zox_tst_spawn_dock_window(world, canvas, "First", float2_half, (int2) { 180, 120 });
            docked = zox_tst_spawn_dock_window(world, canvas, "Second", dock_right, dock_default_size(size, dock_right));
            zox_add(docked, Docked);
            zox_defer_end();
            break;
        case 1:
            zox_tst_waiting = "the windows to open";
            header = zox_get_link(world, floating, DockDragLink);
            if (!zox_tst_stack_opened(world, floating, docked) || !zox_tst_ui_pointer_position(world, canvas, header, &at) ||
                !zox_tst_ui_pointer_position(world, canvas, zox_get_link(world, docked, DockDragLink), &drop)) {
                return 0;
            }
            zox_tst_mouse(at, 0);
            break;
        case 2:
            zox_tst_waiting = "the pointer on the floating header";
            if (zox_tst_mouse_target(world, dbg_player) != header) {
                return 0;
            }
            zox_tst_mouse(at, 1);
            break;
        case 3:
            zox_tst_waiting = "the drag to start";
            if (!zox_getv(header, DraggableState)) {
                return 0;
            }
            zox_tst_mouse(drop, 1);
            break;
        case 4: {
            zox_tst_waiting = "the preview on the other's header";
            const entity preview = zox_get_child_by_id(world, canvas, zox_id(DockPreview));
            if (!preview || zox_has(preview, Invisible)) {
                return 0;
            }
            const entity theirs = zox_get_link(world, docked, DockDragLink);
            zox_tst_check(int2_equals(zox_getv(preview, LayoutSize), zox_getv(theirs, LayoutSize)), "the preview isn't the header's size");
            zox_tst_mouse(drop, 0);
            break;
        }
        case 5:
            zox_tst_waiting = "the dropped window as the tab picked";
            if (!zox_tst_stack_is(world, floating, docked) || docks_find(world, canvas).y != floating) {
                return 0;
            }
            zox_tst_check(zox_getv(floating, LayoutSize).x == size.x / 5 && zox_has(docked, Docked), "it isn't where the other is docked");
            zox_tst_check(zox_getv(header, LayoutPosition).y == -dock_tabs_height - zox_getv(header, LayoutSize).y / 2 && !zox_has(header, Dragable),
                "its header isn't under its tabs, or drags");
            zox_tst_click(world, dbg_player, dock_tab_button(world, floating, docked));
            break;
        case 6:
            zox_tst_waiting = "the other's tab clicked to show it";
            if (!zox_tst_stack_is(world, docked, floating) || docks_find(world, canvas).y != docked ||
                !zox_tst_ui_pointer_position(world, canvas, dock_tab_button(world, docked, floating), &at)) {
                return 0;
            }
            drop = (int2) { at.x - 160, at.y - 60 };
            zox_tst_mouse(at, 0);
            break;
        case 7:
            zox_tst_waiting = "the pointer on the tab";
            if (zox_tst_mouse_target(world, dbg_player) != dock_tab_button(world, docked, floating)) {
                return 0;
            }
            zox_tst_mouse(at, 1);
            break;
        case 8:
            zox_tst_waiting = "the tab's drag to start";
            if (!zox_getv(dock_tab_button(world, docked, floating), DraggableState)) {
                return 0;
            }
            zox_tst_mouse(drop, 1);
            break;
        case 9: {
            zox_tst_waiting = "the tab's window under the pointer, dragged by its header";
            int2 now;
            if (zox_has(floating, DockStacked) || !zox_getv(header, DraggableState) ||
                !zox_tst_ui_pointer_position(world, canvas, header, &now) || abs(now.x - drop.x) > 2 || abs(now.y - drop.y) > 2) {
                return 0;
            }
            zox_tst_mouse(drop, 0);
            break;
        }
        default:
            zox_tst_waiting = "both to be windows as before";
            if (!zox_tst_stack_none(world, floating) || !zox_tst_stack_none(world, docked) || zox_getv(header, DraggableState)) {
                return 0;
            }
            zox_tst_check(!zox_has(floating, Docked) && docks_find(world, canvas).y == docked, "one isn't floating and the other docked");
            return 1;
    }
    step++;
    return 0;
}

static byte zox_tst_stack_closed_ready(ecs* world) {
    static int step;
    static entity canvas, first, second;
    static int2 position;
    zox_tst_step(1.0 / 60);
    zox_tst_progress(step);
    canvas = canvas ? canvas : zox_tst_ui_fixture_canvas(world);
    if (!canvas || zox_has(canvas, Dirty)) {
        return 0;
    }
    switch (step) {
        case 0:
            first = zox_tst_spawn_dock_window(world, canvas, "First", float2_half, (int2) { 180, 120 });
            second = zox_tst_spawn_dock_window(world, canvas, "Second", float2_half, (int2) { 160, 100 });
            break;
        case 1:
            zox_tst_waiting = "the windows to open";
            if (!zox_tst_stack_opened(world, first, second)) {
                return 0;
            }
            zox_defer_begin();
            dock_stack_join(world, first, second);
            zox_defer_end();
            break;
        case 2: {
            zox_tst_waiting = "the second as the first's tab";
            if (!zox_tst_stack_is(world, second, first)) {
                return 0;
            }
            zox_tst_check(int2_equals(zox_getv(first, LayoutSize), zox_getv(second, LayoutSize)), "it isn't the size of the one it's on");
            // moved as its header's drag does, then let go of
            LayoutPosition* place = zox_getm(second, LayoutPosition);
            place->value = int2_add(place->value, (int2) { 60, -20 });
            position = place->value;
            zox_add(second, Dirty);
            break;
        }
        case 3:
            zox_tst_click(world, dbg_player, zox_get_child_by_id(world, zox_get_link(world, second, DockDragLink), zox_id(CloseButton)));
            break;
        default:
            zox_tst_waiting = "the first alone";
            if (zox_valid(second) || !zox_tst_stack_none(world, first)) {
                return 0;
            }
            zox_tst_check(int2_equals(zox_getv(first, LayoutPosition), position), "it's at [%ix%i], not where the closed one was [%ix%i]",
                zox_getv(first, LayoutPosition).x, zox_getv(first, LayoutPosition).y, position.x, position.y);
            zox_tst_check(zox_has(zox_get_link(world, first, DockDragLink), Dragable), "its header doesn't drag");
            return 1;
    }
    step++;
    return 0;
}
