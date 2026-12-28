// window's tab in e's strip, dragged off it's out of the stack (dock_tab_drag)
static void spawn_dock_stack_tab(ecs* world, entity e, entity strip, entity window) {
    const entity title = zox_get_child_by_id(world, zox_get_link(world, window, DockDragLink), zox_id(TextData));
    const TextData* text = title ? zox_get(title, TextData) : NULL;
    char* name = text ? convert_zext_to_text(text->value, text->length) : NULL;
    const entity button = spawn_dock_tab_button(world, strip, name ? name : "", window, window == e, zox_getv(e, Layer) + 1);
    free(name);
    zox_setv(button, DraggableState, 0);
    zox_setv(button, DraggingDelta, int2_zero);
    zox_add(button, Dragable);
}

// window, and what's stacked with it, docked as tabs of target: after its own, window's picked, where target is
void dock_stack_join(ecs* world, entity target, entity window) {
    entity_array_d* windows = dock_stack_windows(world, target);
    entity_array_d* joining = dock_stack_windows(world, window);
    const size_t before = windows->size;
    for (size_t i = 0; i < joining->size; i++) {
        entity_array_d_add(windows, joining->data[i]);
    }
    for (size_t i = 0; i < windows->size; i++) {
        const entity e = windows->data[i];
        entity strip = zox_has(e, DockStacked) ? dock_tabs_strip(world, e) : 0;
        if (strip && i >= before) {
            zox_delete(strip);      // its tabs are in another order here
            strip = 0;
        }
        const size_t first = strip ? before : 0;
        if (!strip) {
            strip = spawn_dock_tabs(world, e, (float2) { 0.5f, 1 }, zox_getv(e, Layer) + 1);
        }
        for (size_t j = first; j < windows->size; j++) {
            spawn_dock_stack_tab(world, e, strip, windows->data[j]);
        }
        zox_add(e, DockStacked);
    }
    dock_stack_show(world, windows, window, target);
    zox_add(zox_get_parent(world, target), Dirty);      // last: its strip is there by then (dock_stack_tidy)
    dispose_entity_array_d(windows);
    dispose_entity_array_d(joining);
}
