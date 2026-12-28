// camera: the player's camera circles a cube, placed each frame and turned to face it
//  bash bsh/build.sh camera --run

// the camera is an entity like the rest: a place and a turn. camera_look_at gives the turn that faces a point
void orbit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Rotation3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position3D, position);
        zox_sys_o(Rotation3D, rotation);
        const float turn = 30 * (float) zox_current_time * degrees_to_radians;     // 30 degrees a second
        position->value = (float3) { sinf(turn) * 3, 1, cosf(turn) * 3 };
        rotation->value = camera_look_at(position->value, float3_zero);
    }
    zox_sys_on_end();
} zoxd_system(orbit_system);

void camera_start_event(iter* it) {
    zox_sys_world();
    spawn_lit_cube(world, 0, float3_zero, (color) { 230, 140, 60, 0 });
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "camera";
    // free: nothing moves the camera but this, as no body or keys are asked for
    zox_game_camera_mode = zox_camera_state_free;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_system(orbit_system, zoxp_update, [out] transforms3.Position3D, [out] transforms3.Rotation3D, [none] cameras.Camera);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(camera_start_event, [none] apps.ScreenReady);
}

// It shows an orange cube, lit on one side, with the view circling it: each side comes to face the sun in turn
