// cube: a lit cube turns in front of the player's camera
//  bash bsh/build.sh cube --run

static void spawn_turning_cube(ecs* world, float3 position, color fill) {
    // a mesh is its corners, a colour each, and which three make each triangle
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshVertices(&vertices, cube2_vertices_length);
    initialize_MeshIndicies(&indices, cube2_indicies_length);
    initialize_MeshColors(&colors, cube2_vertices_length);
    memcpy(vertices.value, cube2_vertices, sizeof(cube2_vertices));
    memcpy(indices.value, cube2_indicies, sizeof(cube2_indicies));
    for (int i = 0; i < colors.length; i++) {
        colors.value[i] = fill;
    }
    const entity e = spawn_lit_mesh(world, 0, position, vertices, indices, colors);     // it frees the arrays
    zox_set_name(e, "cube");
    add_eternal_euler(world, e, (float3) { 20, 45, 0 });    // degrees a second
}

// once the window, the player's camera and the shaders are ready
void cube_start_event(iter* it) {
    zox_sys_world();
    // the camera starts at z 3 and looks down -z
    spawn_turning_cube(world, (float3) { 0, 0, 1.4f }, (color) { 230, 140, 60, 0 });
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "cube";
    zox_game_camera_mode = zox_camera_state_first_person;   // without one it has no field of view, and sees nothing
    zox_vignette = 0;           // the menus' dark corners and grain
    zox_noise_strength = 0;
    // the sun is no entity yet: where it is, and its light on what faces it and on the rest
    render_sun_direction = (float3) { 0.5f, 1, 0.8f };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);   // each player gets a camera and a canvas
    zox_on_add(cube_start_event, [none] apps.ScreenReady);
}

// It shows an orange cube that turns, its top the brightest
