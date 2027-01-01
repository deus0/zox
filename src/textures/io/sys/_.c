void zox_systems_textures_io(ecs* world) {
    zox_system(
        texture_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] textures_io.TextureFile,
        [none] core.Loading,
    );
}