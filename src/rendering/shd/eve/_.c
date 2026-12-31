void zox_events_shaders(ecs* world) {
    zox_on_add(shader_file_manager_event, [none] saves.FileManager, [none] core.Initialize);
    zox_on_add(shader_file_register_event, [none] shaders.ShaderFile, [none] saves.Loaded);
    zox_on_add(render_resource_request_event, [none] rendering.ShaderRequest);
    zox_on_add(render_resource_request_event, [none] rendering.MaterialRequest);
}