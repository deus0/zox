// its wave, drawn again at a new size
static void sound_view_wave_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_in(LayoutSize);
    zox_sys_out(TextureSize);
    zox_sys_out(TextureData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, source);
        zox_sys_i(LayoutSize, size);
        zox_sys_o(TextureSize, drawn);
        zox_sys_o(TextureData, pixels);
        if (!int2_equals(size->value, drawn->value) && sound_view_draw(world, source->value, size->value, pixels)) {
            drawn->value = size->value;
            zox_add(e, TextureDirty);
        }
    }
    zox_sys_on_end();
} zoxd_system(sound_view_wave_system);

static void sound_view_line_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Anchor);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Anchor, anchor);
        anchor->value.x = sound_view_progress(world, zox_get_parent_by_id(world, e, zox_id(SoundUI)));
    }
    zox_sys_on_end();
} zoxd_system(sound_view_line_system);

// what a press of it does: play, or pause while it plays
static void sound_view_symbol_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ActiveState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ActiveState, shown);
        const byte playing = sound_view_playing(world, zox_get_parent_by_id(world, e, zox_id(SoundUI)));
        if (shown->value != playing) {
            shown->value = playing;
            nodegraph_symbol_set(world, e, playing ? play_symbol_pause : play_symbol_play);
        }
    }
    zox_sys_on_end();
} zoxd_system(sound_view_symbol_system);
