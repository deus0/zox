// button: a window with a label, and a button that counts its clicks
//  bash bsh/build.sh button --run

zoxc_int(Clicks);
zox_tag(ClickLabel);        // a link: the button to the label it writes to

void on_click_count(ecs* world, ClickEventData event) {
    const entity button = event.clicked;
    const int clicks = zox_getv(button, Clicks) + 1;
    zox_setv(button, Clicks, clicks);
    char text[32];
    snprintf(text, sizeof(text), "clicked %i", clicks);
    set_entity_text(world, zox_get_link(world, button, ClickLabel), text);
}

static void spawn_counter_window(ecs* world, entity canvas) {
    const byte font_size = 16 * ui_scale;       // ui_scale fits the ui to the screen
    const byte2 padding = byte2_single(6 * ui_scale);
    // the look of every button and label, from the theme
    const entity style = zox_id(Button);
    const color fill = style_fill(world, style);
    const color outline = style_outline(world, style);
    const color font = style_font(world, style);
    const color font_outline = style_font_outline(world, style);
    // x the window, y its header, z its body
    const entity3 window = spawn_window(world, prefab_window, prefab_body, "Counter", canvas, int2_zero,
        int2_single(180 * ui_scale), float2_half, font_size, padding, NULL);
    // an anchor is where in its parent it sits: 0 to 1, from the bottom left
    const entity label = spawn_text(world, prefab_text, window.z, int2_zero, (float2) { 0.5f, 0.7f }, font_size,
        zox_alignment_centre, padding, "clicked 0", font, font_outline);
    // x the button, y its text. No size is given, so it fits its text
    const entity2 button = spawn_button(world, prefab_button, window.z, "Click me", int2_zero, int2_zero,
        (float2) { 0.5f, 0.3f }, zox_alignment_centre, font_size, padding, fill, outline, font, font_outline);
    zox_set_name(button.x, "click_me");
    zox_setv(button.x, Clicks, 0);
    zox_link(world, button.x, ClickLabel, label);
    zox_setv(button.x, ClickEvent, &on_click_count);
}

void button_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_counter_window(world, zox_get_link(world, e, CanvasLink));
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "button";
    zoxd_int(Clicks);
    zoxd_tag(ClickLabel);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);   // each player gets a camera and a canvas
    zox_on_add(button_start_event, [none] apps.ScreenReady);
}

// It shows a window called Counter. Each click on its button adds one to the label over it
