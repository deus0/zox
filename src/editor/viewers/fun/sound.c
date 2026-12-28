static byte sound_view_shows(ecs* world, entity e) {
    const SoundData* data = zox_has(e, SoundData) ? zox_get(e, SoundData) : NULL;
    return data && data->value && data->length;
}

// its wave in size pixels, 0 if there's none
static byte sound_view_draw(ecs* world, entity source, int2 size, TextureData* pixels) {
    if (size.x < 1 || size.y < 1 || !zox_valid(source) || !sound_view_shows(world, source)) {
        return 0;
    }
    const SoundData* data = zox_get(source, SoundData);
    resize_TextureData(pixels, size.x * size.y);
    memset(pixels->value, 0, pixels->length * sizeof(color));
    nodegraph_draw_wave(pixels->value, size, data->value, data->length, nodegraph_wave_peak(data), nodegraph_socket_color);
    return 1;
}

static byte sound_view_playing(ecs* world, entity window) {
    const entity sound = zox_valid(window) ? zox_get_link(world, window, NodegraphSoundLink) : 0;
    return zox_valid(sound) && !zox_has(sound, SoundPaused);
}

// how far through it the window's sound is, 0 to 1
static float sound_view_progress(ecs* world, entity window) {
    const entity sound = zox_valid(window) ? zox_get_link(world, window, NodegraphSoundLink) : 0;
    if (!zox_valid(sound) || !zox_has(sound, SoundRead) || !zox_has(sound, SoundData)) {
        return 0;
    }
    return clampf(zox_get(sound, SoundRead)->now.position / int_max(1, zox_get(sound, SoundData)->length), 0, 1);
}
