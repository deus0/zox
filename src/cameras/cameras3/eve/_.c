void zox_events_cameras3(ecs* world) {
    zox_on_add(
        camera_attach_event,
        [in] core.Target,
        [none] cameras.AttachDirty,
    );
}