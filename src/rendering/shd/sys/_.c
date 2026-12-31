void zox_systems_shaders(ecs* world) {
    zox_system(
        shader_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] shaders.ShaderFile,
        [none] core.Loading,
    );
    zox_system_immediate(
        shader_requests_system,
        zoxp_gpu_upload,
        [none] saves.FileManager,
        [none] saves.FilesReady,
    );
    zox_system(
        shaders_ready_system,
        zoxp_update,
        [none] rendering.ShadersCompiled,
        [none] !rendering.ShadersReady,
    );
}