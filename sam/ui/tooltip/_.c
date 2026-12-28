// tooltip: a line of text that follows the pointer over a button, from the text the button holds
//  bash bsh/build.sh tooltip --run

static void spawn_tipped_button(ecs* world, entity parent, const char* name, const char* tip, float2 anchor) {
    const byte font_size = 16 * ui_scale;       // ui_scale fits the ui to the screen
    const byte2 padding = byte2_single(6 * ui_scale);
    const entity style = zox_id(Button);
    const entity2 button = spawn_button(world, prefab_button, parent, name, int2_zero, int2_zero, anchor,
        zox_alignment_centre, font_size, padding, style_fill(world, style), style_outline(world, style),
        style_font(world, style), style_font_outline(world, style));
    zox_add(button.x, Tooltipper);                          // asks for a tooltip while the pointer is on it
    zox_setv(button.x, TooltipEvent, &tooltip_text_event);  // what it asks with: its TooltipText
    set_TooltipText(world, button.x, tip);
}

// the player's canvas has a tooltip already, from game_ui_players_ready_event: it follows the pointer and shows the text
static void spawn_tooltip_window(ecs* world, entity canvas) {
    const byte font_size = 16 * ui_scale;
    const byte2 padding = byte2_single(6 * ui_scale);
    const entity3 window = spawn_window(world, prefab_window, prefab_body, "Items", canvas, int2_zero,
        int2_single(180 * ui_scale), float2_half, font_size, padding, NULL);
    spawn_tipped_button(world, window.z, "Sword", "Sharp, and heavy", (float2) { 0.5f, 0.7f });
    spawn_tipped_button(world, window.z, "Shield", "Blocks a hit", (float2) { 0.5f, 0.3f });
}

void tooltip_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_tooltip_window(world, zox_get_link(world, e, CanvasLink));
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "tooltip";
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(tooltip_start_event, [none] apps.ScreenReady);
}

// It shows a window with two buttons. Over one, a box follows the pointer saying what it is: Sharp, and heavy or Blocks a hit
