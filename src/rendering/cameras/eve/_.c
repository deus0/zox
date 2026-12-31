static void gpu_dispose_render_cameras_event(iter* it) {
    zox_sys_world();
    gpu_dispose_render_cameras(world);
}

static void gpu_restore_render_cameras_event(iter* it) {
    zox_sys_world();
    gpu_restore_render_cameras(world);
}

void zox_events_render_cameras(ecs* world) {
    zox_on_add(gpu_dispose_render_cameras_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_render_cameras_event, [none] rendering.RenderingRestored);
    zox_on_add(render_camera_on_add, [none] cameras.RenderCamera);
}