static void gpu_dispose_lines3_event(iter* it) {
    zox_sys_world();
    gpu_dispose_lines3(world);
}

static void gpu_restore_lines3_event(iter* it) {
    zox_sys_world();
    gpu_restore_lines3(world);
}

void zox_events_lines3(ecs* world) {
    zox_on_add(gpu_dispose_lines3_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_lines3_event, [none] rendering.RenderingRestored);
    zox_on_add(material_line3D_ready_event, [none] rendering.MaterialReady, [none] lines3.MaterialLine3D);
    zox_on_add(material_line3D_instanced_ready_event, [none] rendering.MaterialReady, [none] lines3.MaterialLine3DInstanced);
    zox_on_add(material_ground_grid_ready_event, [none] rendering.MaterialReady, [none] lines3.MaterialGroundGrid);
}