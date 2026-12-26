void slide_event_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SlideEvent);
    zox_sys_in(SlideBounds);
    zox_sys_in(DraggableState);
    zox_sys_in(LayoutConstraints);
    zox_sys_in(LayoutPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SlideEvent, slideEvent);
        zox_sys_i(SlideBounds, bounds);
        zox_sys_i(DraggableState, state);
        zox_sys_i(LayoutConstraints, limits);
        zox_sys_i(LayoutPosition, pixelPosition);
        if (!state->value || !slideEvent->value) {
            continue;
        }
        entity dragger = zox_get_link(world, e, DraggerLink);
        SlideEventData event_data = (SlideEventData) {
            .dragged = e,
            .player = dragger,
            .value = slide_value(bounds->value, limits->value, pixelPosition->value.x, zox_has(e, SlideWhole)),
        };
        (*slideEvent->value)(world, &event_data);
    }
    zox_sys_on_end();
} zoxd_system(slide_event_system);
