// crates: one block's graph made in code by a rule, its planks a loop, and three crates of it side by side, each its own seed's
//  bash bsh/build.sh crates --run

#define crates_count 3
#define crate_planks 3
#define crate_wood 1        // its colours, a number each in the order the graph adds them
#define crate_frame 2

zoxc_byte(Showing);     // a model the view waits for: its place in the row
zox_tag(Crate);         // the graph that makes them

// a block is a cube of 16 a side, a box's place its low corner, and a later box draws over the ones before
static entity spawn_crate_graph(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "crate", 0);
    entity last = graph;
    block_graph_tint(world, &last, 1);
    block_graph_tint(world, &last, 0.6f);
    block_graph_box(world, &last, 1, byte3_zero, byte3_single(16), crate_frame);
    // planks 4 wide through it each way, 1 of the frame round and between them
    for (byte i = 0; i < crate_planks; i++) {
        const byte at = 1 + i * 5;
        block_graph_box(world, &last, 1, (byte3) { at, 1, 0 }, (byte3) { 4, 14, 16 }, crate_wood);
        block_graph_box(world, &last, 1, (byte3) { 0, 1, at }, (byte3) { 16, 14, 4 }, crate_wood);
    }
    block_graph_surface(world, &last, crate_wood, surface_wood);        // its grain and shades are the seed's
    block_graph_surface(world, &last, crate_frame, surface_wood);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// one graph, a run of it for each: its own fill and its own seed
static void spawn_crates(ecs* world) {
    const color woods[crates_count] = { { 176, 124, 72, 255 }, { 140, 92, 60, 255 }, { 190, 150, 96, 255 } };
    zox_each_begin(Crate);
    for (byte i = 0; i < crates_count; i++) {
        const entity model = spawn_model_lods_generated(world, 0, "crate", e, woods[i], nodegraph_max_depth, i + 1);
        zox_setv(model, Showing, i);
    }
    zox_each_end();
}

static void spawn_crate_view(ecs* world, entity mesh, byte place) {
    const entity view = spawn_mesh3_clone(world, mesh);
    zox_add(view, VoxMesh);
    zox_setv(view, Position3D, ((float3) { (place - 1) * 0.75f, -0.05f, 1.95f }));
    zox_setv(view, Rotation3D, quaternion_identity);
    add_eternal_euler(world, view, (float3) { 0, 40, 0 });      // degrees a second
}

// once its mesh is built, a copy of it is put in view
void show_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Showing);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Showing, place);
        const entity mesh = get_max_model_mesh(world, e);
        if (!zox_valid(mesh) || !mesh_index_count(world, mesh)) {
            continue;
        }
        zox_remove(e, Showing);
        spawn_crate_view(world, mesh, place->value);
    }
    zox_sys_on_end();
} zoxd_system(show_system);

void crates_start_event(iter* it) {
    zox_sys_world();
    spawn_crates(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "crates";
    zoxd_byte(Showing);
    zoxd_tag(Crate);
    zox_game_camera_mode = zox_camera_state_first_person;
    render_sun_direction = (float3) { 0.3f, 0.6f, 1 };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_add(spawn_crate_graph(world), Crate);
    zox_system_1(show_system, zoxp_spawn, [in] zoxgame.Showing);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(crates_start_event, [none] apps.ScreenReady);
}

// It shows three wooden crates turning in a row, each of another wood with its own grain
