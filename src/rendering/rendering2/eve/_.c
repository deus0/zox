static void gpu_dispose_rendering2_event(iter* it) {
    zox_sys_world();
    gpu_dispose_rendering2(world);
}

static void gpu_restore_rendering2_event(iter* it) {
    zox_sys_world();
    gpu_restore_rendering2(world);
}

void zox_events_rendering2(ecs* world) {
    zox_on_add(gpu_dispose_rendering2_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_rendering2_event, [none] rendering.RenderingRestored);
    zox_on_add(material_textured2D_ready_event, [none] rendering.MaterialReady, [none] rendering2.MaterialTextured2D);
    zox_on_add(material_matrixui_ready_event, [none] rendering.MaterialReady, [none] rendering2.attributes_matrixui, [none] !rendering2.MaterialBlur);
    zox_on_add(material_render_texture_ready_event, [none] rendering.MaterialReady, [none] rendering2.MaterialBlur);
}
