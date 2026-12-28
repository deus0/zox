// many: one mesh drawn many times. Each instance is an entity of a place and a link to the mesh, and costs no mesh of its own
//  bash bsh/build.sh many --run

#define grid 7

static void spawn_instances(ecs* world, entity mesh) {
    for (int y = 0; y < grid; y++) {
        for (int x = 0; x < grid; x++) {
            const entity e = zox_ins(world, prefab_renderer_instance);
            zox_set_unique_name(e, "instance");
            zox_set_link(world, e, InstanceLink, mesh);
            zox_setv(e, Position3D, ((float3) { (x - grid / 2) * 0.5f, (y - grid / 2) * 0.5f, -1 }));
            zox_setv(e, Scale1, 0.3f);
            // a different turn each, in the same way as the cube sample
            add_eternal_euler(world, e, (float3) { 30 + x * 20, 20 + y * 20, 0 });    // degrees a second
        }
    }
}

void many_start_event(iter* it) {
    zox_sys_world();
    // the mesh the instances draw. It is drawn too, where it is: apart, under them
    const entity mesh = spawn_lit_cube(world, 0, (float3) { 0, -2.4f, -1 }, (color) { 90, 160, 230, 0 });
    spawn_instances(world, mesh);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "many";
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(many_start_event, [none] apps.ScreenReady);
}

// It shows a grid of 49 small blue cubes, each turning its own way, and the blue cube they are copies of under them
