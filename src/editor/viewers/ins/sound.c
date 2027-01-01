// The sound player: a sound's wave, played, paused and stopped from its header, a line where it is
//  - it plays a copy, as the node graph's waves do (ins/nodegraph_wave.c), so the sound itself isn't triggered
#define sound_view_symbol 16        // pixels
#define sound_view_line 0.002f      // its width, of the wave's

static void button_event_sound_view_play(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(SoundUI));
    const entity sound = zox_get_link(world, window, NodegraphSoundLink), source = zox_getv(window, Target);
    if (zox_valid(sound)) {
        zox_set_tag(sound, SoundPaused, !zox_has(sound, SoundPaused));
    } else if (zox_valid(source) && sound_view_shows(world, source)) {
        nodegraph_sound_start(world, window, source, zox_get(source, SoundData));
    }
}

static void button_event_sound_view_stop(ecs* world, ClickEventData event) {
    nodegraph_sound_set(world, zox_get_parent_by_id(world, event.clicked, zox_id(SoundUI)), 0);
}

static entity spawn_sound_view_symbol(ecs* world, entity header, byte symbol, ClickEvent on_click) {
    const entity button = spawn_viewer_button(world, header, "", editor_button_fill, on_click);
    TextureData pixels = nodegraph_play_pixels(sound_view_symbol, symbol);
    const entity e = spawn_nodegraph_pixels(world, button, int2_single(sound_view_symbol), 0, &pixels);
    dispose_TextureData(&pixels);
    zox_add(e, NodegraphPlaySymbol);
    return e;
}

entity spawn_window_sound(ecs* world, entity canvas, entity source) {
    char name[64], title[96];
    get_editor_entity_label(world, source, name, sizeof(name));
    snprintf(title, sizeof(title), "%s %.2fs", name, zox_get(source, SoundData)->length / (float) sound_sample_rate);
    const entity3 e3 = spawn_viewer_window(world, canvas, title, float2_half, int2_half(zox_getv(canvas, LayoutSize)), editor_icon_sound);
    zox_add(e3.x, SoundUI);
    spawn_sound_view_symbol(world, e3.y, play_symbol_stop, (ClickEvent) { button_event_sound_view_stop });
    const entity play = spawn_sound_view_symbol(world, e3.y, play_symbol_play, (ClickEvent) { button_event_sound_view_play });
    zox_add(play, SoundSymbol);
    zox_setv(play, ActiveState, 0);
    const entity wave = spawn_ui(world, prefab_element, e3.z, float2_half, int2_zero, int2_single(1), int2_zero);
    zox_setv(wave, AnchorSize, float2_one);
    zox_add(wave, SoundWave);
    zox_setv(wave, Target, source);
    color fill = editor_hover_fill;
    const entity line = spawn_nodegraph_pixels(world, wave, int2_single(1), 0, &(TextureData) { .length = 1, .value = &fill });
    zox_setv(line, AnchorSize, ((float2) { sound_view_line, 1 }));
    zox_add(line, SoundLine);
    return e3.x;
}
