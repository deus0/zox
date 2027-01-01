void zox_events_cameras(ecs* world) {
    zox_on_add(
        viewport_resize_event,
        [in] apps.WindowSize,
        [none] apps.App,
        [none] apps.WindowSizeDirty,
    );
}