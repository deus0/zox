// parents: a small cube is the child of a big one that turns, so it is carried round with it
//  bash bsh/build.sh parents --run

static void spawn_turning_pair(ecs* world) {
    const entity big = spawn_lit_cube(world, 0, (float3) { 0, 0, 0.8f }, (color) { 230, 140, 60, 0 });
    zox_set_name(big, "big");
    add_eternal_euler(world, big, (float3) { 0, 45, 0 });       // degrees a second
    // a parent given at spawn is all it takes: its position is then local, from the middle of the parent's
    const entity small = spawn_lit_cube(world, big, float3_zero, (color) { 90, 160, 230, 0 });
    zox_set_name(small, "small");
    zox_setv(small, LocalPosition3D, ((float3) { 1.5f, 0, 0 }));
    zox_setv(small, Scale1, 0.4f);
    // a child is deleted with its parent, a link is not (see the links sample)
}

void parents_start_event(iter* it) {
    zox_sys_world();
    spawn_turning_pair(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "parents";
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(parents_start_event, [none] apps.ScreenReady);
}

// It shows an orange cube turning about its up, and a small blue one going round it with it
