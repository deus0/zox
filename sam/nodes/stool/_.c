// stool: a block's graph written by hand in a file, stool.graph beside this one, a line for each node
//  bash bsh/build.sh stool --run

zox_tag(Showing);       // a model the view waits for
zox_tag(Stool);         // the graph read from the file

// its file says what it is made of, a realm would say which colour its wood is: here it is given
static void spawn_stool(ecs* world) {
    zox_each_begin(Stool);
    const color wood = { 170, 116, 68, 255 };
    const entity model = spawn_model_lods_generated(world, 0, "stool", e, wood, nodegraph_max_depth, 1);
    zox_add(model, Showing);
    zox_each_end();
}

static void spawn_stool_view(ecs* world, entity mesh) {
    const entity view = spawn_mesh3_clone(world, mesh);
    zox_add(view, VoxMesh);
    zox_setv(view, Position3D, ((float3) { 0, -0.05f, 2.55f }));
    zox_setv(view, Rotation3D, quaternion_identity);
    add_eternal_euler(world, view, (float3) { 0, 40, 0 });      // degrees a second
}

// once its mesh is built, a copy of it is put in view
void show_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity mesh = get_max_model_mesh(world, e);
        if (!zox_valid(mesh) || !mesh_index_count(world, mesh)) {
            continue;
        }
        zox_remove(e, Showing);
        spawn_stool_view(world, mesh);
    }
    zox_sys_on_end();
} zoxd_system(show_system);

void stool_start_event(iter* it) {
    zox_sys_world();
    spawn_stool(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "stool";
    zoxd_tag(Showing);
    zoxd_tag(Stool);
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    // a game's own are in its res/graphs and are loaded by themselves; a wrong line is logged with what was expected, and there is no graph
    char path[1100];
    snprintf(path, sizeof(path), "%s/sam/nodes/stool/stool.graph", zox_repo_dir());
    const entity graph = load_nodegraph(world, 0, path);
    if (graph) {
        zox_add(graph, Stool);
    }
    zox_system_1(show_system, zoxp_spawn, [none] zoxgame.Showing);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(stool_start_event, [none] apps.ScreenReady);
}

// It shows a wooden stool turning: a round seat, four darker legs and two bars between them
