// fall: two boxes fall under gravity, the right one through air that slows it. Physics moves what has a velocity and a force
//  bash bsh/build.sh fall --run

#define start_height 1.2f
#define reset_height -1.8f

zox_tag(Dropped);       // the boxes this sample drops again once they have fallen

// a body is moved by physics when it has Position3D, Velocity3D and Acceleration3D, and a Gravity3D adds to its force each frame.
// Forces are added to and never set: physics steps the total and clears it
static entity spawn_box(ecs* world, float x, color fill, byte air) {
    const entity e = spawn_lit_cube(world, 0, (float3) { x, start_height, 0 }, fill);
    zox_set_name(e, air ? "air box" : "free box");
    zox_add(e, Dropped);
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Gravity3D, ((float3) { 0, -1, 0 }));     // metres a second a second, not earth's 9.8: it's slow enough to watch
    if (air) {
        // drag only works on a body that says whether it's on the ground: in the air it slows by air_friction3, so it
        // falls ever slower till its speed is gravity over friction, 1 metre a second here
        zox_add(e, Frictioned);
        zox_setv(e, Grounded, 0);
    }
    return e;
}

// the one thing here that isn't physics: back to the top once out of view
void drop_again_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        if (position->value.y < reset_height) {
            position->value.y = start_height;
            velocity->value = float3_zero;
        }
    }
    zox_sys_on_end();
} zoxd_system(drop_again_system);

void fall_start_event(iter* it) {
    zox_sys_world();
    spawn_box(world, -0.7f, (color) { 230, 140, 60, 0 }, 0);
    spawn_box(world, 0.7f, (color) { 90, 160, 230, 0 }, 1);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "fall";
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zoxd_tag(Dropped);
    zox_system(drop_again_system, zoxp_update, [out] transforms3.Position3D, [out] physics3.Velocity3D, [none] zoxgame.Dropped);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(fall_start_event, [none] apps.ScreenReady);
}

// It shows two boxes at the top falling, the orange one faster and faster, the blue one at a steady speed after a moment.
// Each goes back to the top once it has left the view
