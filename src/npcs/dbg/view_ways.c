// --view-ways <scene>: villagers on their way past each other and what's between, by each way of steering there is, side by side:
//  straight at the next point as they do, going round (ai's sys/round.c), by a brain (ai's sys/steer.c). Then it quits
//  - scenes: street (three each way and one across), doorway (two meet in it), stood (one stands in it a while), post, wall
//  - a floor of its own a chunk wide for each, in chunks of air, the same villagers on all three, by every system the game runs
//  - each frame a step long whatever it took: frame_<n>.bmp, and a line for each: who got there, how long, how long they touched
//  - --view-ways-out <folder>, --view-ways-seed <the realm's>, --view-ways-fps <n>
//  (bsh/tools/view_ways.sh, which makes its clips)
#define view_ways_lanes 3
#define view_ways_most 7                // villagers a lane
#define view_ways_long 2                // chunks
#define view_ways_across 16             // the block along that what's in the way is at
#define view_ways_door 8                // the block across that's open
#define view_ways_high 2                // blocks, a wall
#define view_ways_stands 1.0f           // seconds before they go
#define view_ways_leaves 7.0f           // seconds till who stands in the doorway goes on
#define view_ways_ends 1.0f             // seconds filmed once all are there
#define view_ways_touch 0.43f           // metres, two bodies' boxes and a little

enum { view_ways_street, view_ways_doorway, view_ways_stood, view_ways_post, view_ways_wall, view_ways_scenes };
static const char* const view_ways_names[view_ways_scenes] = { "street", "doorway", "stood", "post", "wall" };
static const char* const view_ways_by[view_ways_lanes] = { "straight", "round", "brain" };

// one's way, metres from the middle of its lane: from, to. late: seconds. Standing where it's from if they're the same
typedef struct {
    float2 from, to;
    float late;
} view_ways_walk;
static const view_ways_walk view_ways_walks[view_ways_scenes][view_ways_most] = {
    { { { -0.5f, -5 }, { -0.3f, 5 }, 0 }, { { 0.4f, -5.6f }, { 0.6f, 5 }, 0 }, { { 0, -6.8f }, { 0.1f, 4.4f }, 0 }, { { -0.4f, 5 }, { -0.4f, -5 }, 0 },
        { { 0.5f, 5.5f }, { 0.2f, -5 }, 0 }, { { 0.1f, 6.8f }, { 0, -4.4f }, 0 }, { { -3, 0.2f }, { 3, -0.2f }, 1 } },
    { { { 0.4f, -3.6f }, { -0.5f, 3.6f }, 0 }, { { -0.3f, 3.7f }, { 0.5f, -3.6f }, 0 } },
    { { { 0.4f, -3.6f }, { -0.5f, 3.6f }, 0 }, { { 0, 0 }, { 1.2f, 1.6f }, view_ways_leaves } },
    { { { 0.1f, -3.6f }, { 0, 3.6f }, 0 }, { { -0.1f, 3.8f }, { 0.1f, -3.6f }, 1.5f } },
    { { { 0.3f, -3.6f }, { 0.2f, 3.6f }, 0 } },
};

typedef struct {
    char out[200];
    int seed, fps;
    byte scene, stage;
    int frames, shots;
    float3 start;               // the floor, the middle of the first lane
    entity realm, terrain;
    entity npcs[view_ways_lanes][view_ways_most];
    entity cameras[view_ways_lanes];
    float there[view_ways_lanes][view_ways_most];   // seconds it took, 0 not yet
    byte went[view_ways_most];
    float touched[view_ways_lanes];                 // seconds, each two of them
    float done;                                     // seconds all have been there
} ViewWays;
zoxc_custom(ViewWays);
zox_tag(ViewWaysRuns);      // at it: its system runs only then

enum { view_ways_opens, view_ways_generates, view_ways_lays, view_ways_builds, view_ways_lands, view_ways_films, view_ways_done };

static int view_ways_count(const ViewWays* view) {
    int count = 0;
    while (count < view_ways_most && (view_ways_walks[view->scene][count].from.y || view_ways_walks[view->scene][count].to.y)) {
        count++;
    }
    return count;
}

// blocks its floor rises at a block of a lane
static int view_ways_rises(byte scene, int x, int z) {
    if (z != view_ways_across) {
        return 0;
    }
    const byte doorway = scene == view_ways_doorway || scene == view_ways_stood;
    return (doorway && x != view_ways_door) || (scene == view_ways_post && x == view_ways_door) ||
        (scene == view_ways_wall && abs(x - view_ways_door) <= 2) ? view_ways_high : 0;
}

static float3 view_ways_place(const ViewWays* view, float scale, int lane, float2 at) {
    return float3_add(view->start, (float3) { lane * 16 * scale + at.x, 0, at.y });
}

static void view_ways_land(ecs* world, ViewWays* view, byte lays) {
    const byte depth = zox_getv(view->terrain, NodeDepth);
    const float scale = zox_getv(view->terrain, BlockScale);
    const entity sand = zox_get_child_by_id(world, view->realm, zox_id(BlockSand)), wood = zox_get_child_by_id(world, view->realm, zox_id(BlockWood));
    const byte laid = zox_valid(sand) ? zox_getv(sand, BlockIndex) : 1, wall = zox_valid(wood) ? zox_getv(wood, BlockIndex) : laid;
    const int height = view_motion_height;
    for (int x = -1; x <= view_ways_lanes; x++) for (int z = -1; z <= view_ways_long; z++) for (int y = -1; y <= 0; y++) {
        const int3 at = { x, height + y, z };
        if (!lays) {
            const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_terrain, view->terrain, at, depth);
            zox_setv(chunk, ChunkEntities, 0);
            zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
            zox_add(chunk, SunnyChunk);
            zox_add(chunk, BottomChunk);
            zox_add(chunk, Loaded);     // nothing's generated in it
            continue;
        }
        const entity chunk = int3_hashmap_get(zox_getm(view->terrain, ChunkLinks)->value, at);
        if (y || !zox_valid(chunk)) {
            continue;
        }
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (int bx = 0; bx < 16; bx++) for (int bz = 0; bz < 16; bz++) {
            const int up = x >= 0 && x < view_ways_lanes ? view_ways_rises(view->scene, bx, z * 16 + bz) : 0;
            for (int i = 0; i <= up; i++) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = i ? wall : laid, .position = (byte3) { bx, view_motion_floor + i, bz } });
            }
        }
    }
    view->start = (float3) { (view_ways_door + 0.5f) * scale, (height * 16 + view_motion_floor + 1) * scale, (view_ways_across + 0.5f) * scale };
}

static void view_ways_spawn(ecs* world, ViewWays* view) {
    const entity kind = view_character_kind(world, view->realm, "villager");
    const float scale = zox_getv(view->terrain, BlockScale);
    for (int lane = 0; lane < view_ways_lanes; lane++) for (int i = 0; zox_valid(kind) && i < view_ways_count(view); i++) {
        const view_ways_walk walk = view_ways_walks[view->scene][i];
        const float2 to = { walk.to.x - walk.from.x, walk.to.y - walk.from.y };
        const float3 at = float3_add(view_ways_place(view, scale, lane, walk.from), (float3) { 0, 0.75f, 0 });
        const float yaw = view->scene == view_ways_stood && i ? (float) M_PI : atan2f(to.x, to.y);
        const entity e = spawn_character3_npc(world, kind, view->realm, view->terrain, view->seed + i * 7, 0, 0, at,
            quaternion_from_euler((float3) { 0, yaw, 0 }), NULL);
        zox_setv(e, DefaultBehaviour, zox_behaviour_idle);
        zox_remove(e, Jumper);      // no hops by chance
        if (lane == 1) {
            zox_set(e, WayRound, { 0 });
        } else if (lane == 2) {
            spawn_steer_brain(world, e, steer_by_hand);
        }
        view->npcs[lane][i] = e;
    }
}

static byte view_ways_built(ecs* world, const ViewWays* view) {
    for (int lane = 0; lane < view_ways_lanes; lane++) for (int i = 0; i < view_ways_count(view); i++) {
        if (!view_character_built(world, view->npcs[lane][i])) {
            return 0;
        }
    }
    return 1;
}

static void view_ways_open(ecs* world, ViewWays* view) {
    const float scale = zox_getv(view->terrain, BlockScale);
    const byte street = view->scene == view_ways_street;
    for (int lane = 0; lane < view_ways_lanes; lane++) {
        const float3 middle = view_ways_place(view, scale, lane, (float2) { 0, 0 });
        const float3 eye = float3_add(middle, float3_scale(float3_normalize((float3) { 0.15f, 1.6f, -1 }), street ? 9 : 7.5f));
        view->cameras[lane] = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, middle), view_character_fov,
            viewport_grid_cell(lane, view_ways_lanes, 1));
        zox_setv(view->cameras[lane], Color, view_character_behind);
        for (int i = 0; i < view_ways_count(view); i++) {
            zox_delete_safe(zox_get_link(world, view->npcs[lane][i], MarkerLink));      // a quest's over its head
        }
    }
}

// off they go, each once it's time
static void view_ways_go(ecs* world, ViewWays* view, float t) {
    const float scale = zox_getv(view->terrain, BlockScale);
    const byte doorway = view->scene == view_ways_doorway || view->scene == view_ways_stood;
    for (int i = 0; i < view_ways_count(view); i++) {
        const view_ways_walk walk = view_ways_walks[view->scene][i];
        if (view->went[i] || t < walk.late) {
            continue;
        }
        view->went[i] = 1;
        const float side = walk.from.y < 0 ? -1 : 1;
        for (int lane = 0; lane < view_ways_lanes; lane++) {
            PathWaypoints way = { 0 };
            if (doorway && walk.from.y) {
                add_to_PathWaypoints(&way, view_ways_place(view, scale, lane, (float2) { 0, side }));
                add_to_PathWaypoints(&way, view_ways_place(view, scale, lane, (float2) { 0, -side }));
            } else if (doorway) {
                add_to_PathWaypoints(&way, view_ways_place(view, scale, lane, (float2) { 0, 1 }));
            }
            add_to_PathWaypoints(&way, view_ways_place(view, scale, lane, walk.to));
            zox_set_ptr(view->npcs[lane][i], PathWaypoints, way);
            dispose_PathWaypoints(&way);
            zox_setv(view->npcs[lane][i], Behaviour, zox_behaviour_path);
        }
    }
}

// 1 once all are there
static byte view_ways_measure(ecs* world, ViewWays* view, float t) {
    const int count = view_ways_count(view);
    byte all = 1;
    for (int lane = 0; lane < view_ways_lanes; lane++) for (int i = 0; i < count; i++) {
        const entity e = view->npcs[lane][i];
        if (view->went[i] && !view->there[lane][i] && !zox_has(e, PathWaypoints)) {
            view->there[lane][i] = t - view_ways_walks[view->scene][i].late;
        }
        all &= view->there[lane][i] > 0;
        for (int j = 0; j < i; j++) {
            const float3 off = float3_sub(zox_getv(e, Position3D), zox_getv(view->npcs[lane][j], Position3D));
            view->touched[lane] += float3_length((float3) { off.x, 0, off.z }) < view_ways_touch ? 1.0f / view->fps : 0;
        }
    }
    return all;
}

static void view_ways_report(const ViewWays* view) {
    const int count = view_ways_count(view);
    for (int lane = 0; lane < view_ways_lanes; lane++) {
        int there = 0;
        float took = 0, last = 0;
        for (int i = 0; i < count; i++) {
            there += view->there[lane][i] > 0;
            took += view->there[lane][i];
            last = fmaxf(last, view->there[lane][i]);
        }
        zox_log("[view_ways] %-8s %-8s there [%i] of [%i] in [%.1f] s, the last [%.1f], touched each other [%.1f] s", view_ways_names[view->scene],
            view_ways_by[lane], there, count, took / int_max(1, there), last, view->touched[lane]);
    }
}

static byte view_ways_stage(ecs* world, ViewWays* view) {
    const float t = view->frames / (float) view->fps - view_ways_stands;
    switch (view->stage) {
        case view_ways_opens:
            if (!zox_valid(local_game) || !zox_valid(main_app) || view->frames < 5) {
                return view_ways_opens;
            }
            view_alone(world);
            disable_npcs = 1;       // none streamed in
            disable_frustum_culling = 1;
            view->realm = spawn_realm(world, local_game, view->seed);
            realm_generate_start(world, view->realm);
            return view_ways_generates;
        case view_ways_generates:
            if (realm_generating(world, view->realm) || view->frames < 90) {
                return view_ways_generates;
            }
            view->terrain = spawn_terrain(world, view->realm, view->seed);
            return view_ways_lays;
        case view_ways_lays:
            if (view->frames == 1 || view->frames == 60) {
                view_ways_land(world, view, view->frames == 60);
            }
            return view->frames > 60 ? view_ways_builds : view_ways_lays;
        case view_ways_builds:
            if (view->frames < 60) {
                return view_ways_builds;
            }
            if (!view->npcs[0][0]) {
                view_ways_spawn(world, view);
                return view->npcs[0][0] ? view_ways_builds : view_ways_done;
            }
            if (!view_ways_built(world, view)) {
                return view_ways_builds;
            }
            view_ways_open(world, view);
            zox_time_step = 1.0 / view->fps;
            return view_ways_lands;
        case view_ways_lands:
            return view->frames < view->fps * 2 ? view_ways_lands : view_ways_films;
        default:
            if (t >= 0) {
                view_ways_go(world, view, t);
                view->done += view_ways_measure(world, view, t) ? 1.0f / view->fps : 0;
            }
            view_shoot_frame(view->out, &view->shots);
            if (view->done < view_ways_ends && t < 24) {
                return view_ways_films;
            }
            view_ways_report(view);
            return view_ways_done;
    }
}

void view_ways_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ViewWays);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ViewWays, view);
        if (zox_screenshot_request[0]) {
            continue;
        }
        if (view->stage == view_ways_done) {
            engine_end();
            continue;
        }
        const byte stage = view_ways_stage(world, view);
        view->frames = stage == view->stage ? view->frames + 1 : 0;
        view->stage = stage;
    }
    zox_sys_on_end();
} zoxd_system(view_ways_system);

static void process_launch_view_ways(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "npcs"), argv)) {
            continue;
        }
        const entity e = zox_lookup(world, "view_ways");
        ViewWays* view = zox_getm(e, ViewWays);
        if (!strcmp(argv[1], "--view-ways")) {
            while (view->scene < view_ways_scenes && strcmp(view_ways_names[view->scene], argv[2])) {
                view->scene++;
            }
            if (view->scene == view_ways_scenes) {
                zox_loge("[view_ways] no scene [%s]", argv[2]);
                view->scene = 0;
                view->stage = view_ways_done;
            }
            zox_add(e, ViewWaysRuns);
            zox_enable(zox_id(view_ways_system));
        } else if (!strcmp(argv[1], "--view-ways-out")) {
            snprintf(view->out, sizeof(view->out), "%s", argv[2]);
        } else if (!strcmp(argv[1], "--view-ways-seed")) {
            view->seed = int_max(1, atoi(argv[2]));
        } else if (!strcmp(argv[1], "--view-ways-fps")) {
            view->fps = int_max(1, atoi(argv[2]));
        }
    }
}

static void spawn_view_ways(ecs* world) {
    zoxd(ViewWays);
    zoxd_tag(ViewWaysRuns);
    // off till its launch argument asks for a run
    zox_system_1(
        view_ways_system,
        zoxp_dbg_end,
        [out] npcs.ViewWays,
        [none] npcs.ViewWaysRuns
    );
    zox_disable(zox_id(view_ways_system));
    static const char* launch_args[] = { "--view-ways", "--view-ways-out", "--view-ways-seed", "--view-ways-fps" };
    spawn_launch_args(world, zox_lookup(world, "npcs"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    zox_on_add(process_launch_view_ways, [none] args.ArgInvoke);
    const entity e = zox_new();
    zox_set_name(e, "view_ways");
    zox_set(e, ViewWays, { .out = ".", .seed = 1, .fps = 30 });
}
