/*
 * +----------------------------------------------------------+
 * | Zox Module: HUDS                                         |
 * |                                                          |
 * |  Main Menu - Options - Save Games - Taskbars             |
 * |                                                          |
 * +----------------------------------------------------------+
 */
const byte huds_max_list_elements = 128;
const byte zox_huds_header_font_size = 22;
const byte zox_huds_element_font_size = 10;
const byte zox_huds_list_padding = 8;
const byte zox_huds_window_alignment = zox_alignment_centre;
const float2 zox_huds_window_anchor = (float2) { 0.5f, 0.7f };
byte zox_disable_screen_fader = 0;

#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "eve/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#ifdef zox_tests
    #include "tst/_.c"
#endif
#ifndef zox_disable_net
    #include "net/_.c"
#endif

void import_huds(ecs* world) {
    zox_module(huds);
    ui_window3_pose = huds3_window_pose;
    // zox_module_dispose(dispose_gameui);
    // initialize_TaskbarData();
    zox_components_game_ui(world);
    take_input_device(world, zox_id(MapTerminal), zox_id(Keyboard), 20);
    zox_systems_game_ui(world);
    spawn_prefabs_game_ui(world);
    zox_events_huds(world);
    spawn_launch_arg(world, zox_lookup(world, "huds"), "--autostart");
    huds_continue_arg = spawn_launch_arg(world, zox_lookup(world, "huds"), "--continue");
    spawn_taskbar_manager(world);
    add_taskbar_button(world, (TaskbarData) {
        .index = 10,
        .spawn = &zox_tst_render_texture_character,
        .component_id = zox_id(MenuMirror),
        .texture_name = "taskbar_mirror",
        .tooltip_text = "Mirror"
    });
    // every game can be paused
    add_touch_button(world, (TouchButton) { .click = { &button_event_pause_game }, .corner = float2_top_left, .picture = "taskbar_paused" });
#ifdef zox_tests
    zox_tsts_huds(world);
#endif
#ifndef zox_disable_net
    zox_add_module(hudsnet);
#endif
}
