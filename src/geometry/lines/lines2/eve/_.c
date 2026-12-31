static void gpu_restore_lines2_event(iter* it) {
    zox_sys_world();
    gpu_restore_lines2(world);
}

void zox_events_lines2(ecs* world) {
    zox_on_add(gpu_restore_lines2_event, [none] rendering.RenderingRestored);
    zox_on_add(material_line2D_ready_event, [none] rendering.MaterialReady, [none] lines2.MaterialLine2D);
}