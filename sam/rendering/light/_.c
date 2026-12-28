// light: the sun is a direction and a strength, here swung round a cube so its lit side and its dark side move
//  bash bsh/build.sh light --run

zoxc_float(SunTurn);       // degrees

// the sun isn't an entity yet: render_sun_direction points at it from the world, render_ambient_light reaches every side.
// A face is as bright as its angle to the sun, so the faces turned away have only the ambient
void sun_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_begin();
    zox_sys_out(SunTurn);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SunTurn, turn);
        turn->value += 40 * delta_time;      // degrees a second
        const float radians = turn->value * degrees_to_radians;
        render_sun_direction = (float3) { sinf(radians), 0.6f, cosf(radians) };
    }
    zox_sys_on_end();
} zoxd_system(sun_system);

static void spawn_cubes_and_sun(ecs* world) {
    // turned a little, so the camera sees a top and two sides
    const entity left = spawn_lit_cube(world, 0, (float3) { -0.9f, 0, 0 }, (color) { 220, 220, 220, 0 });
    const entity right = spawn_lit_cube(world, 0, (float3) { 0.9f, 0, 0 }, (color) { 220, 220, 220, 0 });
    zox_setv(left, Rotation3D, quaternion_from_euler(((float3) { 0.5f, 0.6f, 0 })));     // radians
    zox_setv(right, Rotation3D, quaternion_from_euler(((float3) { 0.5f, -0.6f, 0 })));
    const entity sun = zox_new();
    zox_set_name(sun, "sun");
    zox_setv(sun, SunTurn, 0.0f);
}

void light_start_event(iter* it) {
    zox_sys_world();
    spawn_cubes_and_sun(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "light";
    zoxd_float(SunTurn);
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_light = float3_single(0.9f);
    render_ambient_light = float3_single(0.15f);
    zox_system(sun_system, zoxp_update, [out] zoxgame.SunTurn);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(light_start_event, [none] apps.ScreenReady);
}

// It shows two grey cubes, seen at an angle from above, bright on the sides the sun is on and dark on the others, the sun going round
