// controls: a toggle and a slider in a window, each writing its value to a label
//  bash bsh/build.sh controls --run

zox_tag(ValueLabel);        // a link: a control to the label it writes to

void on_toggle(ecs* world, const ToggleEventData* data) {
    char text[32];
    snprintf(text, sizeof(text), "light %s", data->value ? "on" : "off");
    set_entity_text(world, zox_get_link(world, data->e, ValueLabel), text);
}

// the slider's event comes from its handle, the part that is dragged
void on_slide(ecs* world, const SlideEventData* data) {
    char text[32];
    snprintf(text, sizeof(text), "volume %i", (int) data->value);
    set_entity_text(world, zox_get_link(world, data->dragged, ValueLabel), text);
}

static void spawn_controls_window(ecs* world, entity canvas) {
    const byte font_size = 16 * ui_scale;       // ui_scale fits the ui to the screen
    const byte2 padding = byte2_single(6 * ui_scale);
    const entity style = zox_id(Button);
    const color fill = style_fill(world, style);
    const color outline = style_outline(world, style);
    const color font = style_font(world, style);
    const color font_outline = style_font_outline(world, style);
    const entity3 window = spawn_window(world, prefab_window, prefab_body, "Controls", canvas, int2_zero,
        int2_single(200 * ui_scale), float2_half, font_size, padding, NULL);
    const entity label = spawn_text(world, prefab_text, window.z, int2_zero, (float2) { 0.5f, 0.85f }, font_size,
        zox_alignment_centre, padding, "light off", font, font_outline);
    const entity toggle = spawn_toggle(world, prefab_button, window.z, "Light", int2_zero, int2_zero, (float2) { 0.5f, 0.6f },
        font_size, padding, fill, outline, font, font_outline, 0);      // the last, 0, is its value: off
    zox_link(world, toggle, ValueLabel, label);
    zox_setv(toggle, ToggleEvent, &on_toggle);
    const entity label2 = spawn_text(world, prefab_text, window.z, int2_zero, (float2) { 0.5f, 0.4f }, font_size,
        zox_alignment_centre, padding, "volume 5", font, font_outline);
    // the value, then its smallest and biggest in a float2, then 1 for whole numbers, the handle's width and the label on its track
    const entity2 slider = spawn_slider(world, prefab_slider, prefab_handle, window.z, "Volume", int2_zero,
        (int2) { 160 * ui_scale, 24 * ui_scale }, (float2) { 0.5f, 0.2f }, 5, (float2) { 0, 10 }, 1, 16 * ui_scale, fill,
        outline, font_size, font, font_outline);
    zox_link(world, slider.y, ValueLabel, label2);
    zox_setv(slider.y, SlideEvent, &on_slide);
}

void controls_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_controls_window(world, zox_get_link(world, e, CanvasLink));
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "controls";
    zoxd_tag(ValueLabel);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(controls_start_event, [none] apps.ScreenReady);
}

// It shows a window called Controls: a toggle that writes light on or light off over it, and a slider from 0 to 10 that writes its volume
