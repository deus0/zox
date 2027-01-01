void zox_events_textures_io(ecs* world) {
    zox_on_add(texture_file_register_event, [none] textures_io.TextureFile, [none] saves.Loaded);
}