static void gpu_restore_textures_event(iter* it) {
    zox_sys_world();
    gpu_restore_textures(world);
}

void zox_events_textures(ecs* world) {
    zox_on_add(gpu_restore_textures_event, [none] rendering.RenderingRestored);
}