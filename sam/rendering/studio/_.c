// studio: a voxel model of a graph lit as in a studio, by the game's renderer, seen as bsh/tool.sh view_model sees it
//  bash bsh/build.sh studio --run --model <a .graph file>
//  --game: in the light the game had before. --shadows: its soft shadows too. --smooth: its mesh smooth. --cpu: its mesh made on the cpu. --times: how long each way takes. --angle 35: turned so far. --spin 20: turning, degrees a second
//  --across 9 --seconds 10 --novsync: 81 of it filling the same view, their frames timed
//  --turn 120 --out <folder>: once round in so many pictures, frame_<n>.bmp, its cube seen as view_character --turn sees it, on a plain grey

typedef struct {
    char file[512];
    byte depth;
    float angle, spin;
    int across;             // copies across and up, an odd number
    float seconds;          // its frames timed for so long, then said; 0 none
    byte times;             // its meshes made each way, timed, then said
    int frames;
    double time, slowest, gpu;
    entity graph, model, shown;
    float2 look;            // the height it looks at, and how high the view is
    float3 middle;          // its cube's, from the mesh's own, that it turns about
    int turn, turned, waits;    // the pictures of a turn, those asked for, and the frames since it was last turned
    char out[200];
} Studio;
zoxc_custom(Studio);

// of its cube: the height a turn looks at, how high its view is, and how far it looks down
#define studio_turn_at 0.45f
#define studio_turn_tall 1.04f
#define studio_turn_down 3

static void studio_launch(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "zoxgame"), argv)) {
            zox_each_begin(Studio);
                Studio studio = *zox_get(e, Studio);
                if (!strcmp(argv[1], "--game")) {
                    zox_studio_light = 0;
                } else if (!strcmp(argv[1], "--smooth")) {
                    zox_marching_models = 1;
                } else if (!strcmp(argv[1], "--times")) {
                    studio.times = 1;
                } else if (!strcmp(argv[1], "--cpu")) {
                    zox_vox_gpu_meshing = 0;
                } else if (!strcmp(argv[1], "--shadows")) {
                    zox_studio_shadows = 1;
                } else if (!strcmp(argv[1], "--model")) {
                    snprintf(studio.file, sizeof(studio.file), "%s", argv[2]);
                } else if (!strcmp(argv[1], "--depth")) {
                    studio.depth = atoi(argv[2]);
                } else if (!strcmp(argv[1], "--turn")) {
                    studio.turn = atoi(argv[2]);
                    fog_density = 0;    // or its light is greyer than it is
                } else if (!strcmp(argv[1], "--out")) {
                    snprintf(studio.out, sizeof(studio.out), "%s", argv[2]);
                } else if (!strcmp(argv[1], "--across")) {
                    studio.across = atoi(argv[2]);
                } else if (!strcmp(argv[1], "--seconds")) {
                    studio.seconds = atof(argv[2]);
                } else {
                    *(!strcmp(argv[1], "--angle") ? &studio.angle : &studio.spin) = atof(argv[2]);
                }
                zox_set_ptr(e, Studio, studio);
            zox_each_end();
        }
    }
}

void studio_start_event(iter* it) {
    zox_sys_world();
    SkyPalette day = { { 107, 140, 189 }, { 237, 219, 209 } };
    zox_each_begin(Studio);
        if (zox_get(e, Studio)->turn) {
            day = (SkyPalette) { { 118, 126, 136 }, { 118, 126, 136 } };
        }
    zox_each_end();
    studio_light_set(world, zox_studio_light);
    zox_each_begin(Game);
        initialize_game_sky(world, e, spawn_skybox(world, e, shader_skybox), day, day);
    zox_each_end();
    zox_each_begin(Studio);
        Studio studio = *zox_get(e, Studio);
        if (!studio.file[0]) {
            snprintf(studio.file, sizeof(studio.file), "%s/graphs/models/coin.graph", zox_repo_raw());
        }
        studio.graph = load_nodegraph(world, 0, studio.file);
        zox_set_ptr(e, Studio, studio);
    zox_each_end();
}

// a turn's next picture, once it has stood so for a few frames
static void studio_turn(Studio* studio) {
    if (studio->turned >= studio->turn || zox_screenshot_request[0]) {
        return;
    }
    studio->angle = studio->turned * 360.0f / studio->turn;
    if (++studio->waits == 4) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/frame_%04i.bmp", studio->out, studio->turned);
    } else if (studio->waits > 4) {
        studio->waits = 0;
        if (++studio->turned == studio->turn) {
            zox_log("[studio] turned in [%i] pictures", studio->turn);
            fflush(stdout);
        }
    }
}

#define studio_times 5
// how long a mesh of its model takes to make, each way, the quickest of a few: on the cpu a worker's time. On the gpu a worker filling its
//  grid, the main thread sending it, and the gpu till its faces are counted
static void studio_time_meshes(ecs* world, entity vox, byte depth) {
    vox_gpu_source source;
    if (!vox_gpu_source_set(world, &source, vox, vox, zox_block_material_solid, depth)) {
        return;
    }
    double cpu = 1e9;
    int triangles = 0;
    for (byte i = 0; i < studio_times; i++) {
        MeshIndicies indicies = { 0 };
        MeshVertices vertices = { 0 };
        MeshColors colors = { 0 };
        const double began = get_time_ms();
        build_marching_mesh(world, vox, depth, zox_block_material_solid, &indicies, &vertices, &colors);
        cpu = fmin(cpu, get_time_ms() - began);
        triangles = indicies.length / 3;
        resize_MeshIndicies(&indicies, 0);
        resize_MeshVertices(&vertices, 0);
        resize_MeshColors(&colors, 0);
    }
    zox_log("[studio] times, smooth on the cpu: [%.2f] ms, [%i] triangles", cpu, triangles);
    if (depth > vox_gpu_depth_max) {
        return;
    }
    byte* grid = malloc(gpu_mesh_grid_bytes(depth) * 2);
    GpuMesher mesher = { 0 };
    for (byte smooth = 0; smooth < 2; smooth++) {
        double fill = 1e9, sent = 1e9, done = 1e9;
        uint faces = 0;
        for (byte i = 0; i < studio_times; i++) {
            uint present;
            gpu_mesh_shape shape;
            const double began = get_time_ms();
            memset(grid, 0, gpu_mesh_grid_bytes(depth) * 2);
            vox_gpu_fill(grid, zox_get(vox, VoxelNode), NULL, source.materials, source.kind, depth, &present, &shape);
            const double filled = get_time_ms();
            if (!mesher.program && !gpu_mesher_create(&mesher, shape.faces + 1)) {
                free(grid);
                return;
            }
            mesher.smooth = smooth;
            const double begins = get_time_ms();
            vox_gpu_mesh_grid(&mesher, grid, depth, present, source.materials, source.kind, zox_get(vox, ColorRGBs), NULL);
            const double sends = get_time_ms();
            faces = gpu_mesher_read_faces(&mesher);
            fill = fmin(fill, filled - began);
            sent = fmin(sent, sends - begins);
            done = fmin(done, get_time_ms() - sends);
        }
        zox_log("[studio] times, %s on the gpu: fill [%.2f] ms, send [%.2f] ms, the gpu [%.2f] ms, [%u] triangles", smooth ? "smooth" : "blocks", fill, sent, done, faces * 2);
    }
    gpu_mesher_dispose(&mesher);
    free(grid);
    fflush(stdout);
}

static void studio_spawn_model(ecs* world, Studio* studio) {
    studio->model = spawn_vox_lods(world, 0, "studio_model", studio->depth, NULL);
    zox_setv(studio->model, Color, ((color) { 196, 150, 104, 255 }));
    zox_setv(studio->model, Seed, 1);
    set_block_vox_graph(world, studio->model, studio->graph);
}

// instances of its mesh, in a square, and how far to look from to see them
static void studio_spawn_copies(ecs* world, Studio* studio, entity mesh) {
    float3 low, high;
    mesh_box(world, mesh, &low, &high);
    const float wide = fmaxf(fmaxf(-low.x, high.x), fmaxf(-low.z, high.z)) * 1.4142f;
    const int2 window = zox_getv(main_app, WindowSize);
    studio->look = (float2) { (low.y + high.y) * 0.5f, fmaxf(high.y - low.y, 2 * wide * window.y / window.x) * 1.3f };
    for (int j = 0; j < studio->across * studio->across; j++) {
        const entity copy = zox_ins(world, prefab_renderer_instance);
        zox_set_link(world, copy, InstanceLink, mesh);
        zox_setv(copy, Position3D, ((float3) { (j % studio->across - studio->across / 2) * wide * 2, (j / studio->across - studio->across / 2) * wide * 2, 0 }));
        studio->shown = j == studio->across * studio->across / 2 ? copy : studio->shown;
    }
    studio->look.y *= studio->across;
    if (studio->turn) {
        const float cube = zox_getv(studio->model, BlockScale) * octree_size(zox_getv(studio->model, NodeDepth));
        const float3 size = float3_scale(int3_to_float3(zox_getv(studio->model, ChunkSize)), zox_getv(studio->model, BlockScale));
        studio->middle = (float3) { (cube - size.x) * 0.5f, 0, (cube - size.z) * 0.5f };
        studio->look = (float2) { studio_turn_at * cube - size.y * 0.5f, studio_turn_tall * cube };
        zox_log("[studio] its cube [%f], the mesh of it [%f %f %f]", cube, size.x, size.y, size.z);
    }
}

// drawn, it has its light box made: nothing is timed nor pictured till it is there
static byte studio_is_lit(ecs* world, const Studio* studio) {
    return !zox_studio_light || zox_getv(studio->model, LightVolumeGPULink);
}

static void studio_pose(ecs* world, const Studio* studio) {
    const float4 turned = quaternion_from_axis_angle((float3) { 0, 1, 0 }, studio->angle * degreesToRadians);
    zox_setv(studio->shown, Rotation3D, turned);
    if (studio->turn) {
        zox_setv(studio->shown, Position3D, float3_scale(float4_rotate_float3(turned, studio->middle), -1));
    }
}

// its graph read, then its model made, then an instance of its mesh, then turned
void studio_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Studio);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Studio, studio);
        if (!zox_valid(studio->graph)) {
            continue;
        }
        if (!studio->model) {
            studio_spawn_model(world, studio);
            continue;
        }
        if (!zox_valid(studio->model) || zox_has(studio->model, Generating)) {
            continue;
        }
        if (!studio->shown) {
            const entity mesh = get_lodded_model(world, studio->model, studio->depth);
            if (!zox_valid(mesh) || zox_has(mesh, BuildMesh) || !mesh_index_count(world, mesh)) {
                continue;
            }
            studio_spawn_copies(world, studio, mesh);
            zox_log("[studio] it is there, [%i] triangles", mesh_index_count(world, mesh) / 3);
            fflush(stdout);
        }
        if (!studio_is_lit(world, studio)) {
            continue;
        }
        if (studio->times) {
            studio_time_meshes(world, studio->model, studio->depth);
            studio->times = 0;
        }
        // the first second isn't counted, its uploads are
        studio->time += delta_time;
        if (studio->seconds && studio->time > 1) {
            studio->frames++;
            studio->slowest = fmax(studio->slowest, delta_time);
            studio->gpu += zox_gpu_frame_ms;
            if (studio->time > studio->seconds + 1) {
                zox_log("[studio] [%s] [%i] copies: fps [%.0f], slowest frame [%.2f] ms, the gpu [%.3f] ms", zox_studio_light ? "studio" : "game",
                    studio->across * studio->across, studio->frames / (studio->time - 1), studio->slowest * 1000, studio->gpu / studio->frames);
                fflush(stdout);
                studio->seconds = 0;
            }
        }
        if (studio->turn) {
            studio_turn(studio);
        }
        studio->angle += studio->spin * fminf((float) delta_time, 0.05f);
        studio_pose(world, studio);
    }
    zox_sys_on_end();
} zoxd_system(studio_system);

void studio_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    float2 look = { 0, 1 };
    byte turns = 0;
    zox_each_begin(Studio);
        look = zox_get(e, Studio)->look;
        turns = zox_get(e, Studio)->turn != 0;
    zox_each_end();
    const float down = (turns ? studio_turn_down : 8) * degreesToRadians, off = look.y * 0.5f / tanf(10 * degreesToRadians);
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Rotation3D);
    zox_sys_out(FieldOfView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position3D, position);
        zox_sys_o(Rotation3D, rotation);
        zox_sys_o(FieldOfView, view);
        view->value = 20;
        position->value = (float3) { 0, look.x + sinf(down) * off, cosf(down) * off };
        rotation->value = camera_look_at(position->value, (float3) { 0, look.x, 0 });
    }
    zox_sys_on_end();
} zoxd_system(studio_view_system);

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "studio";
    zox_studio_light = 1;
    zoxd(Studio);
    const entity studio = zox_new();
    zox_set(studio, Studio, { .depth = 7, .angle = 35, .across = 1 });
    static const char* launch_args[] = { "--model", "--depth", "--angle", "--spin", "--game", "--smooth", "--cpu", "--times", "--shadows", "--across", "--seconds", "--turn", "--out" };
    spawn_launch_args(world, zox_lookup(world, "zoxgame"), launch_args, 13);
    zox_on_add(studio_launch, [none] args.ArgInvoke);
    zox_game_camera_mode = zox_camera_state_free;
    render_sun_direction = (float3) { 0.46f, 0.56f, 0.69f };
    zox_system_1(studio_system, zoxp_spawn, [out] Studio);
    zox_system(studio_view_system, zoxp_update, [out] transforms3.Position3D, [out] transforms3.Rotation3D, [out] cameras.FieldOfView, [none] cameras.Camera);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(studio_start_event, [none] apps.ScreenReady);
}

// It shows the model in a soft sun, a curve of it smooth, a hollow dark
