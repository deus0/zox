// particles: short lived cubes thrown up by a fountain, pulled down by their own gravity, fading as they go
//  bash bsh/build.sh particles --run

zoxc_int(Thrown);      // how many the fountain has thrown, which spreads them

// a timer ticks, and each tick throws one. A particle is spawned like any entity, with a life (DestroyInTime) that its fade follows
void fountain_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_out(Thrown);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TimerState, ticked);
        zox_sys_o(Thrown, thrown);
        if (!ticked->value) {
            continue;
        }
        const float spread = ++thrown->value * 2.4f;     // radians, round the fountain
        const entity e = spawn_particle3_from(world, prefab_particle3_cube, (float3) { 0, -1, 0 }, float3_zero,
            (color) { 90, 160, 230, 255 });
        zox_setv(e, Scale1, 5);      // the side in voxels, 1/16 of a metre each
        zox_setv(e, Velocity3D, ((float3) { cosf(spread) * 0.6f, 3.2f, sinf(spread) * 0.6f }));    // metres a second
        zox_setv(e, Gravity3D, ((float3) { 0, -3.2f, 0 }));
        zox_setv(e, DestroyInTime, 2.0f);
        zox_setv(e, FadeOutTime, 2.0f);
    }
    zox_sys_on_end();
} zoxd_system(fountain_system);

static void spawn_fountain(ecs* world) {
    const entity fountain = zox_new();
    zox_set_name(fountain, "fountain");
    zox_setv(fountain, Thrown, 0);
    zox_setv(fountain, TimerRate, 0.03);       // seconds between ticks
    zox_setv(fountain, TimerTime, 0.0);
    zox_setv(fountain, TimerState, 0);
}

void fountain_start_event(iter* it) {
    zox_sys_world();
    spawn_fountain(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "particles";
    zoxd_int(Thrown);
    zox_game_camera_mode = zox_camera_state_first_person;
    zox_system_1(fountain_system, zoxp_spawn, [in] timing.TimerState, [out] zoxgame.Thrown);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(fountain_start_event, [none] apps.ScreenReady);
}

// It shows blue cubes thrown up from low in the view, falling in a ring and fading out
