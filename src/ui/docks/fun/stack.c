// Windows docked as tabs of one another: a stack. They share a place, docked or floating, and one is seen at a time
//  - each has a strip of its own at its top (DockTabs), a tab for every window of the stack, itself picked: a window closed
//    takes its tabs out of the others' strips with it (DockTabLink)
//  - the others wait behind it (DockBehind): at the same place but moved off the canvas, whatever they do there is unseen
//  - a window alone has no strip (dock_stacks_tidy)

// its stack's windows in their tabs' order, itself alone if it has none
static entity_array_d* dock_stack_windows(ecs* world, entity window) {
    entity_array_d* windows = create_entity_array_d(4);
    const entity strip = zox_has(window, DockStacked) ? dock_tabs_strip(world, window) : 0;
    if (!strip) {
        entity_array_d_add(windows, window);
        return windows;
    }
    entity_array_d* buttons = zox_children_collect(world, strip, zox_id(DockTabButton));
    for (size_t i = 0; i < buttons->size; i++) {
        const entity e = zox_get_link(world, buttons->data[i], DockTabLink);
        if (zox_valid(e) && zox_has(e, DockStacked)) {
            entity_array_d_add(windows, e);
        }
    }
    dispose_entity_array_d(buttons);
    return windows;
}

// the one seen, the last once that has closed or left
static entity dock_stack_shown(ecs* world, const entity_array_d* windows) {
    for (size_t i = 0; i < windows->size; i++) {
        if (!zox_has(windows->data[i], DockBehind)) {
            return windows->data[i];
        }
    }
    return windows->size ? windows->data[windows->size - 1] : 0;
}

// is it behind another's tab, one that's seen
static byte dock_is_behind(ecs* world, entity window) {
    if (!zox_has(window, DockBehind)) {
        return 0;
    }
    entity_array_d* windows = dock_stack_windows(world, window);
    const byte behind = dock_stack_shown(world, windows) != window;
    dispose_entity_array_d(windows);
    return behind;
}

// all of them where one is (itself behind or not), shown in front
static void dock_stack_place(ecs* world, const entity_array_d* windows, entity shown, entity at) {
    const float2 anchor = zox_getv(at, Anchor);
    const int2 size = zox_getv(at, LayoutSize);
    int2 position = zox_getv(at, LayoutPosition);
    position.y -= zox_has(at, DockBehind) * dock_behind_shift;
    const byte docked = zox_has(at, Docked);
    for (size_t i = 0; i < windows->size; i++) {
        const entity e = windows->data[i];
        const byte behind = e != shown;
        zox_setv(e, Anchor, anchor);
        zox_setv(e, LayoutSize, size);
        zox_setv(e, LayoutPosition, ((int2) { position.x, position.y + behind * dock_behind_shift }));
        zox_set_tag(e, DockBehind, behind);
        zox_set_tag(e, Docked, docked);
    }
}

static void dock_stack_show(ecs* world, const entity_array_d* windows, entity shown, entity at) {
    const byte docked = zox_has(at, Docked);
    dock_stack_place(world, windows, shown, at);
    if (!docked) {
        zox_add(shown, BoundToParent);
        zox_add(zox_get_link(world, shown, DockDragLink), Dragable);
    }
    if (at != shown) {
        zox_setv(zox_get_parent(world, shown), WindowToTop, shown);     // not one left by another: that one may be on top
    }
    zox_add(shown, Dirty);
}

// window's tab picked, in its stack
void dock_stack_select(ecs* world, entity window) {
    if (dock_is_behind(world, window)) {
        entity_array_d* windows = dock_stack_windows(world, window);
        dock_stack_show(world, windows, window, dock_stack_shown(world, windows));
        dispose_entity_array_d(windows);
    }
}

// off its tab, where it is; the ones left show another (dock_stacks_tidy, dock_tabs_layout)
static void dock_tab_leave(ecs* world, entity window) {
    if (zox_has(window, DockTab)) {
        zox_delete(dock_tab_button(world, zox_get_parent(world, window), window));
        zox_remove(window, DockTab);
        zox_remove(window, DockBehind);
    }
    if (zox_has(window, DockStacked)) {
        zox_delete(dock_tabs_strip(world, window));
        zox_remove(window, DockStacked);
        zox_remove(window, DockBehind);
    }
}
