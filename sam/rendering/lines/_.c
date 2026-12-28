// lines: a line is an entity from a point to a point. The axes stay, a sweeping hand leaves lines that fade after a second
//  bash bsh/build.sh lines --run

zoxc_float(Angle);      // degrees

// the timing module's timer ticks 20 times a second, and each tick draws one line of the hand
void hand_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_out(Angle);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TimerState, ticked);
        zox_sys_o(Angle, angle);
        if (!ticked->value) {
            continue;
        }
        angle->value += 9;
        const float radians = angle->value * degrees_to_radians;
        const float3 tip = { cosf(radians) * 1.5f, sinf(radians) * 1.5f, 0 };
        // then its thickness and the seconds it lives. 0 is for ever
        spawn_line3c(world, float3_zero, tip, 3, 1, (color_rgb) { 240, 200, 60 });
    }
    zox_sys_on_end();
} zoxd_system(hand_system);

static void spawn_axes_and_hand(ecs* world) {
    spawn_line3c(world, float3_zero, (float3) { 1.5f, 0, 0 }, 4, 0, (color_rgb) { 230, 60, 60 });
    spawn_line3c(world, float3_zero, (float3) { 0, 1.5f, 0 }, 4, 0, (color_rgb) { 60, 200, 60 });
    spawn_line3c(world, float3_zero, (float3) { 0, 0, 1.5f }, 4, 0, (color_rgb) { 70, 110, 240 });
    const entity hand = zox_new();
    zox_set_name(hand, "hand");
    zox_setv(hand, Angle, 0.0f);
    zox_setv(hand, TimerRate, 0.05);       // seconds between ticks
    zox_setv(hand, TimerTime, 0.0);
    zox_setv(hand, TimerState, 0);
}

void lines_start_event(iter* it) {
    zox_sys_world();
    spawn_axes_and_hand(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "lines";
    zoxd_float(Angle);
    zox_game_camera_mode = zox_camera_state_first_person;
    zox_system_1(hand_system, zoxp_spawn, [in] timing.TimerState, [out] zoxgame.Angle);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(lines_start_event, [none] apps.ScreenReady);
}

// It shows a red, a green and a blue line, the x, y and z axes, and a yellow hand sweeping round, leaving a fan that fades
