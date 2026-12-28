// model: a voxel model made by a node graph built in code, then shown turning
//  bash bsh/build.sh model --run

zox_tag(Showing);       // a model the view waits for
zox_tag(Mushrooms);     // the graph that makes it

// a chain of nodes run in order on a model: its size, its colours, shapes filled with a colour's voxel, its end
static entity spawn_mushroom_graph(ecs* world) {
    const byte3 size = get_scaled_size(nodegraph_max_depth, float3_one);
    const float3 ratio = float3_single(0.9f);
    entity n = spawn_node_model_size(world, ratio, ratio);
    const entity first = n;
    n = node_chain(world, n, spawn_node_model_colors(world, (color) { 235, 220, 190, 255 }, 1));      // voxel 1
    n = node_chain(world, n, spawn_node_model_colors(world, (color) { 200, 50, 40, 255 }, 1));        // voxel 2
    // a shape is a middle and a size in voxels
    const byte3 stem_middle = { size.x / 2, size.y * 3 / 10, size.z / 2 };
    const byte3 stem_size = { size.x * 4 / 10, size.y * 6 / 10, size.z * 4 / 10 };
    const byte3 cap_middle = { size.x / 2, size.y * 7 / 10, size.z / 2 };
    const byte3 cap_size = { size.x, size.y * 6 / 10, size.z };
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), stem_middle, stem_size, 1));
    n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), cap_middle, cap_size, 2));
    // cream spots round the cap, at tenths of its size, so a turn shows
    const byte3 spots[] = { { 10, 7, 5 }, { 0, 7, 5 }, { 5, 7, 10 }, { 5, 7, 0 }, { 5, 10, 5 } };
    const byte3 spot = { size.x / 8, size.y / 8, size.z / 8 };
    for (int i = 0; i < 5; i++) {
        const byte3 middle = { size.x * spots[i].x / 10, size.y * spots[i].y / 10, size.z * spots[i].z / 10 };
        n = node_chain(world, n, spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), middle, spot, 1));
    }
    node_chain(world, n, spawn_node_model_end(world));
    return spawn_model_graph(world, 0, "mushroom", first);
}

static void spawn_mushroom(ecs* world) {
    zox_each_begin(Mushrooms);
    // the last is a voxel's size in the world: 1/40 makes the model a metre and a half
    const entity model = spawn_blueprint_models_materials(world, 0, e, 7, "mushroom", nodegraph_max_depth, 1, NULL, 1 / 40.0f).x;
    zox_add(model, Showing);
    zox_each_end();
}

static void spawn_mushroom_view(ecs* world, entity mesh) {
    const entity view = spawn_mesh3_clone(world, mesh);
    zox_add(view, VoxMesh);
    zox_setv(view, Position3D, ((float3) { 0, -0.2f, 2.2f }));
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
        spawn_mushroom_view(world, mesh);
    }
    zox_sys_on_end();
} zoxd_system(show_system);

void model_start_event(iter* it) {
    zox_sys_world();
    spawn_mushroom(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "model";
    zoxd_tag(Showing);
    zoxd_tag(Mushrooms);
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_add(spawn_mushroom_graph(world), Mushrooms);
    zox_system_1(show_system, zoxp_spawn, [none] zoxgame.Showing);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(model_start_event, [none] apps.ScreenReady);
}

// It shows a red capped mushroom with a cream stem and cream spots, turning
