// push: the same push on two boxes, one in the air and one on the ground, which grips and stops it sooner
//  bash bsh/build.sh push --run

#define start_x -2.0f

// each tick of its timer a box is put back and pushed again. physics3_kick adds to its force for the frame: a push
// is a change of velocity, and drag (Frictioned) slows what is Grounded by a stronger drag than what is not
void push_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        zox_sys_o(Position3D, position);
        if (!ticked->value) {
            continue;
        }
        position->value.x = start_x;
        physics3_kick(world, e, (float3) { 3, 0, 0 });      // metres a second
    }
    zox_sys_on_end();
} zoxd_system(push_system);

static void spawn_pushed_box(ecs* world, float y, color fill, byte grounded) {
    const entity e = spawn_lit_cube(world, 0, (float3) { start_x, y, 0 }, fill);
    zox_set_name(e, grounded ? "ground box" : "air box");
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_add(e, Frictioned);
    zox_setv(e, Grounded, grounded);
    zox_setv(e, TimerRate, 3.0);       // seconds between pushes
    zox_setv(e, TimerTime, 0.0);
    zox_setv(e, TimerState, 0);
}

void push_start_event(iter* it) {
    zox_sys_world();
    spawn_pushed_box(world, 0.7f, (color) { 90, 160, 230, 0 }, 0);
    spawn_pushed_box(world, -0.7f, (color) { 230, 140, 60, 0 }, 1);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "push";
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_system(push_system, zoxp_update, [in] timing.TimerState, [out] transforms3.Position3D, [none] physics3.Velocity3D);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(push_start_event, [none] apps.ScreenReady);
}

// It shows two boxes pushed to the right every 3 seconds: the blue one in the air glides far, slowing, and the orange one on the ground stops after a short slide
