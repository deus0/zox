// --view-structure <kinds>: a town's kinds of building seen from all round and inside, then quits (bsh/tools/view_structure.sh, which
//  makes its pictures of what's written here)
//  - kinds: a list, "elder,house": home_types' names, or "portal"; a row each in its pictures
//  - alone on flat ground, a small town of its own (the tool passes --flatlands); --view-structure-town: the one of its kind
//    closest to the middle of the realm's first region, where it stands
//  - its views from its own size, door and storeys (view_structure_place): front, side, back, above, street (its front at eye height), then in each storey one from
//    by its door and one from the far corner (door, corner, door2, corner2), a cellar's last. And its whole town from high over it
//    (over), only when it's asked for
//  - --view-structure-time <hour>, 12 unless said; every frame view_step long
//  - <row>_<view>.bmp of each in turn, as big as the window; or a clip, frame_<n>.bmp, of its front and inside its door:
//    --view-structure-day <seconds> a whole day over it from that hour, its cameras still, --view-structure-turn round it,
//    --view-structure-live <seconds> as it goes on from that hour, its cameras still
//  - --view-structure-panel <names>: those views alone
//  - --view-structure-out <folder>, --view-structure-seed <the realm's>
#define view_structure_rows 6
#define view_structure_outside 5        // views from outside, then two a storey
#define view_structure_views 11
#define view_structure_over 255         // its town's, no storey's
#define view_structure_street 12        // blocks out of its front one in the street stands
#define view_structure_street_across -4
#define view_structure_wide 1.2f        // of a panel's height
#define view_structure_fov 45.0f
#define view_structure_inside_fov 85.0f
#define view_structure_fill 0.85f
#define view_structure_over_fill 1.05f  // little but its town, a bright sky round it darkens the picture
#define view_structure_lawn 12          // blocks of open ground round one alone
#define view_structure_settle 30        // frames with nothing left to do: lights spread, its people settle
#define view_structure_moved 6          // of them again at each view
#define view_structure_turn 240         // frames once round it
#define view_structure_wait 3000        // frames to give up after

enum { view_structure_opens, view_structure_generates, view_structure_regions, view_structure_streams, view_structure_shoots,
    view_structure_next, view_structure_ends };

typedef struct {
    char kinds[200], out[200], panels[100];
    int seed;
    byte town, turn;
    float hour;
    float day, live;        // a day's clip and one at its hour, seconds long, 0 none
    byte stage;
    int frames, settled, shots;
    byte count;
    byte views[view_structure_views];   // which each row shows
    byte views_count;
    byte shown;             // of its rows' views, the one pictured now
    entity camera;          // its pictures', at each view in turn
    entity realm, terrain;
    entity homes[view_structure_rows];
    entity streamers[view_structure_rows];      // in each: what's round it stays there whichever view it is
    entity cameras[view_structure_rows * view_structure_views];
} ViewStructure;
zoxc_custom(ViewStructure);
zox_tag(ViewStructures);    // at it: its system runs only then

static const float3 view_structure_ways[] = { { -0.35f, 0.3f, 1 }, { -1, 0.3f, 0.3f }, { 0.35f, 0.3f, -1 },
    { -0.5f, 1.3f, 0.8f } };

static const char* view_structure_name(byte view, char* name, int size) {
    static const char* const outside[] = { "front", "side", "back", "above", "street" };
    if (view == view_structure_over) {
        return "over";
    }
    if (view < view_structure_outside) {
        return outside[view];
    }
    const byte storey = (view - view_structure_outside) / 2;
    snprintf(name, size, storey ? "%s%i" : "%s", (view - view_structure_outside) & 1 ? "corner" : "door", storey + 1);
    return name;
}

static inline byte view_structure_clip(const ViewStructure* view) {
    return view->day > 0 || view->live > 0 || view->turn;
}

// its levels, then its cellar
static byte view_structure_storeys(const TownHome* h) {
    return h->portal ? 1 : home_levels(h) + home_type(h->style)->cellar;
}

// its blocks over its floor, its roof's too
static int view_structure_tall(const TownHome* h) {
    const HomeType* type = home_type(h->style);
    const int2 half = home_half_local(h);
    return h->height + (h->portal ? 0 : type->peaked * (int_min(half.x, half.y) + 1));
}

// a point in its frame (blocks: across, up from its floor, out of its front) in the world
static float3 view_structure_point(const TownHome* h, float3 at, float scale) {
    const int2 across = build_turn(h->facing, 1, 0), out = build_turn(h->facing, 0, 1);
    return (float3) { (h->center.x + 0.5f + at.x * across.x + at.z * out.x) * scale, (h->floor + at.y) * scale,
        (h->center.y + 0.5f + at.x * across.y + at.z * out.y) * scale };
}

// a view's eye and what it looks at; ground: over its floor, where one in the street stands; turn: radians round it, one from
//  outside
static void view_structure_place(const TownHome* h, byte view, int ground, float turn, float scale, float3* eye, float3* target) {
    const int2 half = home_half_local(h);
    if (view == view_structure_outside - 1) {
        *eye = view_structure_point(h, (float3) { view_structure_street_across, float_max(5, ground + 4), half.y + view_structure_street }, scale);
        *target = view_structure_point(h, (float3) { 0, 4.7f, half.y }, scale);
        return;
    }
    if (view < view_structure_outside) {
        const float tall = view_structure_tall(h), reach = 2 * sqrtf(half.x * half.x + half.y * half.y) + 1;
        const float3 middle = { 0, 1 + tall * 0.42f, 0 };
        const float3 way = float3_normalize(view_structure_ways[view]);
        const float3 turned = { way.x * cosf(turn) + way.z * sinf(turn), way.y, way.z * cosf(turn) - way.x * sinf(turn) };
        const float away = view_away(float_max(tall, reach / view_structure_wide), view_structure_fill, view_structure_fov) + reach * 0.5f;
        *eye = view_structure_point(h, float3_add(middle, float3_scale(turned, away)), scale);
        *target = view_structure_point(h, middle, scale);
        return;
    }
    const byte inside = view - view_structure_outside;
    const float up = (inside / 2 < home_levels(h) ? inside / 2 : -1) * home_level_height;
    const float3 door = { 0.2f, up + 4.3f, half.y - 1 }, corner = { half.x - 1.1f, up + 4.5f, 1.1f - half.y };
    const byte far_one = inside & 1;
    *eye = view_structure_point(h, far_one ? corner : door, scale);
    *target = view_structure_point(h, (float3) { far_one ? -half.x * 0.5f : 0, up + 2.4f, far_one ? half.y : -half.y }, scale);
}

static byte view_structure_is(ecs* world, entity home, const char* name) {
    return zox_has(home, PortalHouse) ? !strcmp(name, "portal") : !strcmp(name, home_type(zox_getv(home, HomeStyle))->name);
}

static entity view_structure_closest(ecs* world, const char* name, int2 middle) {
    const entity kinds[] = { zox_id(Home), zox_id(ElderHouse), zox_id(ShopHouse), zox_id(PortalHouse) };
    entity found = 0;
    int best = 0;
    for (byte k = 0; k < sizeof(kinds) / sizeof(*kinds); k++) {
        iter it = zox_each_id(world, kinds[k]);
        while (zox_each_next(it)) {
            for (int i = 0; i < it.count; i++) {
                const entity e = it.entities[i];
                if (zox_is_prefab(e) || !view_structure_is(world, e, name)) {
                    continue;
                }
                const int2 at = int2_sub(zox_getv(e, BlockPosition2), middle);
                const int distance = abs(at.x) + abs(at.y);
                if (!found || distance < best) {
                    found = e;
                    best = distance;
                }
            }
        }
    }
    return found;
}

// one of a kind on its own, its door to +z, in a town with no walls nor roads round it, drawn once this frame's done
static entity view_structure_alone(ecs* world, ViewStructure* view, const char* name, entity region, int2 at) {
    byte style = 0;
    while (style < home_types_count && strcmp(home_types[style].name, name)) {
        style++;
    }
    const byte portal = !strcmp(name, "portal");
    TerrainHeights th;
    if ((style == home_types_count && !portal) || !terrain_heights_begin(world, view->terrain, &th)) {
        return 0;
    }
    const byte2 half = style == home_type_elder ? (byte2) { 4, 6 } : style == home_type_shop ? (byte2) { shop_half_wide, 6 } : home_type(style)->levels > 1 ? (byte2) { 4, 5 } : (byte2) { 3, 4 };
    const byte2 size = { half.x * 2, half.y * 2 };
    const byte side = 2 * (home_steps + view_structure_lawn) + size.y;
    // its middle, where its elder stands, out in front of the door
    const int2 middle = { at.x, at.y + half.y + home_steps + 4 };
    const entity town = spawn_town(world, prefab_town, region, view->seed, middle, byte2_single(side), 0, 0);
    zox_add(town, TownWallsDisabled);
    zox_setv(town, GenerateTown, 0);
    const byte floor = home_floor_level(terrain_height_at(&th, at));
    if (portal) {
        return spawn_portal_house(world, prefab_portal_house, town, view->terrain, view->seed, at, floor, 0, int2_zero);
    }
    if (style == home_type_elder) {
        return spawn_elder_house(world, prefab_elder_house, town, view->seed, at, size, floor, 0);
    }
    if (style == home_type_shop) {
        return spawn_shop(world, prefab_shop, town, view->seed, at, size, floor, 0);
    }
    const entity e = spawn_home(world, prefab_home, town, view->seed, at, size, floor, 0);
    zox_setv(e, HomeStyle, style);
    zox_setv(e, HomeHeight, home_height_of(style));
    return e;
}

static void view_structure_find(ecs* world, ViewStructure* view, entity region) {
    const int blocks = maps_dump_region_blocks(world, view->terrain);
    if (!view->town) {      // none but its own
        iter it = zox_each_id(world, zox_id(Town));
        while (zox_each_next(it)) {
            for (int i = 0; i < it.count; i++) {
                if (!zox_is_prefab(it.entities[i])) {
                    zox_delete(it.entities[i]);
                }
            }
        }
    }
    char names[200];
    snprintf(names, sizeof(names), "%s", view->kinds);
    for (char* rest = names, *name; (name = strtok_r(rest, ",", &rest)) && view->count < view_structure_rows;) {
        const int2 at = { blocks / 4 + view->count * (blocks / 2 / view_structure_rows), blocks / 2 };
        const entity e = view->town ? view_structure_closest(world, name, int2_single(blocks / 2)) :
            view_structure_alone(world, view, name, region, at);
        if (e) {
            view->homes[view->count++] = e;
        } else {
            zox_loge("[view_structure] no [%s]%s", name, view->town ? " in the towns round there" : "");
        }
    }
}

// the views its rows show: those asked for, or a clip's two, or all of the one with the most storeys
static void view_structure_choose(ecs* world, ViewStructure* view) {
    const byte clip = view_structure_clip(view);
    const char* asked = view->panels[0] ? view->panels : clip ? "front,door" : "";
    byte storeys = 1;
    for (byte i = 0; i < view->count; i++) {
        const TownHome h = town_home(world, view->homes[i]);
        storeys = byte_max(storeys, view_structure_storeys(&h));
    }
    char names[100];
    if (asked[0]) {
        snprintf(names, sizeof(names), "%s", asked);
        for (char* rest = names, *name; (name = strtok_r(rest, ",", &rest));) {
            if (!strcmp(name, "over") && view->views_count < view_structure_views) {
                view->views[view->views_count++] = view_structure_over;
            }
            for (byte i = 0; i < view_structure_outside + storeys * 2 && view->views_count < view_structure_views; i++) {
                char own[16];
                if (!strcmp(view_structure_name(i, own, sizeof(own)), name)) {
                    view->views[view->views_count++] = i;
                }
            }
        }
    }
    for (byte i = 0; !view->views_count && !asked[0] && i < view_structure_outside + storeys * 2 && i < view_structure_views; i++) {
        view->views[i] = i;
    }
    view->views_count = view->views_count ? view->views_count : int_min(view_structure_outside + storeys * 2, view_structure_views);
}

// high over a building's town, all of it in sight
static byte view_structure_look_over(ecs* world, const ViewStructure* view, entity home, entity camera) {
    const entity town = zox_get_parent(world, home);
    if (!zox_valid(town) || !zox_has(town, ZoneSize)) {
        return 0;
    }
    const float scale = zox_getv(view->terrain, BlockScale);
    const int2 middle = zox_getv(town, BlockPosition2);
    const byte2 size = zox_getv(town, ZoneSize);
    const float away = view_away(float_max(size.y, size.x / view_structure_wide), view_structure_over_fill, view_structure_fov);
    const float3 target = { (middle.x + 0.5f) * scale, zox_getv(home, HomeFloor) * scale, (middle.y + 0.5f) * scale };
    const float3 eye = float3_add(target, float3_scale(float3_normalize((float3) { 0, 1, -0.35f }), away * scale));
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, target));
    zox_setv(camera, FieldOfView, view_structure_fov);
    zox_setv(camera, StreamerLevel, stream_level_tunk);     // far from its home, whose tunks are loaded
    return 1;
}

// a row's view on a camera, 0 if it hasn't that storey
static byte view_structure_look(ecs* world, const ViewStructure* view, int shown, entity camera) {
    const TownHome h = town_home(world, view->homes[shown / view->views_count]);
    const byte seen = view->views[shown % view->views_count];
    if (seen == view_structure_over) {
        return view_structure_look_over(world, view, view->homes[shown / view->views_count], camera);
    }
    if (seen >= view_structure_outside + view_structure_storeys(&h) * 2) {
        return 0;
    }
    float3 eye, target;
    const int2 street = int2_add(h.center, build_turn(h.facing, view_structure_street_across, home_half_local(&h).y + view_structure_street));
    TerrainHeights th;
    const int ground = terrain_heights_begin(world, view->terrain, &th) ? terrain_height_at(&th, street) - h.floor : 0;
    view_structure_place(&h, seen, ground, view->turn ? view->shots * 2 * (float) M_PI / view_structure_turn : 0,
        zox_getv(view->terrain, BlockScale), &eye, &target);
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, target));
    zox_setv(camera, FieldOfView, seen < view_structure_outside ? view_structure_fov : view_structure_inside_fov);
    return 1;
}

static entity view_structure_camera(ecs* world, const ViewStructure* view, float4 cell) {
    const entity camera = spawn_viewport_camera(world, main_app, float3_zero, quaternion_identity, view_structure_fov, cell);
    prefab_add_streamer(world, camera);
    zox_set_link(world, camera, StreamLink, view->terrain);
    zox_setv(camera, StreamerLevel, stream_level_region);
    zox_add(camera, BiomeLinker);       // its biome's sky
    return camera;
}

// a clip's cameras, a panel each, or its pictures' one
static void view_structure_open(ecs* world, ViewStructure* view) {
    view_structure_choose(world, view);
    const float scale = zox_getv(view->terrain, BlockScale);
    for (byte row = 0; row < view->count; row++) {
        const TownHome h = town_home(world, view->homes[row]);
        const entity town = zox_get_parent(world, view->homes[row]);
        const byte over = view->views[0] == view_structure_over && zox_valid(town) && zox_has(town, BlockPosition2);
        const int2 middle = over ? zox_getv(town, BlockPosition2) : h.center;
        view->streamers[row] = spawn_streamer(world, prefab_streamer, view->terrain,
            float3_scale((float3) { middle.x + 0.5f, h.floor + 2, middle.y + 0.5f }, scale));
        zox_setv(view->streamers[row], StreamerLevel, stream_level_tunk);
    }
    const int count = view->count * view->views_count;
    if (!view_structure_clip(view)) {
        view->camera = view_structure_camera(world, view, viewport_grid_cell(0, 1, 1));
        view_structure_look(world, view, 0, view->camera);
        return;
    }
    const int across = zox_has(main_app, WindowSize) ? view_across(zox_getv(main_app, WindowSize), count, view_structure_wide) : count;    // --headless has no window
    for (int i = 0; i < count; i++) {
        view->cameras[i] = view_structure_camera(world, view, viewport_grid_cell(i, across, count / across));
        view_structure_look(world, view, i, view->cameras[i]);
    }
}

static byte view_structure_streaming(ecs* world, const ViewStructure* view) {
    const int chunks = maps_view_busy(world, view->terrain), models = zox_count_types(ModelRun);
    const int displays = zox_count_types(StockDisplay);
    const byte loads = zox_has(view->terrain, Loading), sky = maps_view_sky_busy(world, view->terrain);
    const byte lost = !zox_get_link(world, view->camera ? view->camera : view->cameras[0], TunkLink);
    byte streams = 0;
    for (byte row = 0; row < view->count; row++) {
        const entity e = view->streamers[row];
        streams |= zox_has(e, StreamDirty) || zox_has(e, StreamUpdate);
    }
    if (view->frames % 60 == 59) {
        zox_log("[view_structure] [%i] chunks, [%i] models and [%i] displays to go%s%s%s%s", chunks, models, displays, loads ? ", loading" : "",
            sky ? ", its sky blends" : "", lost ? ", its camera has no biome" : "", streams ? ", streaming" : "");
    }
    return streams || chunks || models || (!headless && (displays || loads || sky || lost));
}

// its clock: an hour, a day's clip on from there, one as it goes on at the pace of a day in play
static void view_structure_clock(ecs* world, const ViewStructure* view) {
    const float lasts = view->day > 0 ? view->day : sun_day_length;
    const float passed = view->stage == view_structure_shoots ? view->shots * (float) view_step / lasts : 0;
    const float day = fmodf(view->hour / 24 + passed, 1) + 1 - sun_day_start;
    zox_setv(view->realm, ClockTime, (double) day * sun_day_length);
}

// a frame of it: the stage it's at next
static byte view_structure_stage(ecs* world, ViewStructure* view) {
    switch (view->stage) {
        case view_structure_opens:
            if (!zox_valid(local_game) || !zox_valid(main_app) || view->frames < 5) {
                return view_structure_opens;
            }
            view_alone(world);
            view->realm = spawn_realm(world, local_game, view->seed);
            realm_generate_start(world, view->realm);
            return view_structure_generates;
        case view_structure_generates:
            if (realm_generating(world, view->realm)) {
                return view_structure_generates;
            }
            if (!view->terrain) {
                view->terrain = spawn_terrain(world, view->realm, view->seed);
                return view_structure_generates;
            }
            {
                const float middle = maps_dump_region_blocks(world, view->terrain) * 0.5f * zox_getv(view->terrain, BlockScale);
                const entity streamer = spawn_streamer(world, prefab_streamer, view->terrain, float3_single(middle));
                zox_setv(streamer, StreamerLevel, stream_level_region);
            }
            return view_structure_regions;
        case view_structure_regions: {
            // the regions round it too: a town's roads out wait on them
            byte done = !zox_get(view->terrain, TerrainSpawnQueue)->count;
            const RegionLinks* regions = zox_get(view->terrain, RegionLinks);
            for (int i = 0; i < 9 && done; i++) {
                const entity region = int2_hashmap_get(regions->value, (int2) { i % 3 - 1, i / 3 - 1 });
                done = zox_valid(region) && maps_dump_region_done(world, region);
            }
            if (!done) {
                return view_structure_regions;
            }
            if (!view->count) {
                view_structure_find(world, view, int2_hashmap_get(regions->value, int2_zero));
                return view->count ? view_structure_regions : view_structure_ends;
            }
            view_structure_open(world, view);
            return view_structure_streams;
        }
        case view_structure_streams:
            view->settled = view_structure_streaming(world, view) ? 0 : view->settled + 1;
            if (view->frames > view_structure_wait) {
                zox_loge("[view_structure] still streaming, pictured as it is");
            } else if (view->settled < view_structure_settle) {
                return view_structure_streams;
            }
            return view_structure_shoots;
        case view_structure_next:       // taken: its camera at the next
            view->settled = view_structure_settle - view_structure_moved;
            do {
                view->shown++;
            } while (view->shown < view->count * view->views_count && !view_structure_look(world, view, view->shown, view->camera));
            return view->shown < view->count * view->views_count ? view_structure_streams : view_structure_ends;
        default: {
            const int frames = view->turn ? view_structure_turn : (int) (float_max(view->day, view->live) / view_step);
            if (!frames) {
                char name[16];
                snprintf(name, sizeof(name), "%i_%i", view->shown / view->views_count, view->shown % view->views_count);
                view_shoot(view->out, name);
                return view_structure_next;
            }
            view_shoot_frame(view->out, &view->shots);
            return view->shots >= frames ? view_structure_ends : view_structure_shoots;
        }
    }
}

void view_structure_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ViewStructure);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ViewStructure, view);
        if (zox_screenshot_request[0]) {
            continue;
        }
        if (view->stage == view_structure_ends) {
            engine_end();
            continue;
        }
        const byte stage = view_structure_stage(world, view);
        view->frames = stage == view->stage ? view->frames + 1 : 0;
        view->stage = stage;
        if (zox_valid(view->realm)) {
            view_structure_clock(world, view);
        }
        if (view->turn && stage == view_structure_shoots) {
            for (int j = 0; j < view->count * view->views_count; j++) {
                view_structure_look(world, view, j, view->cameras[j]);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(view_structure_system);

static void process_view_structure(ecs* world, char** argv) {
    const entity e = zox_lookup(world, "view_structure");
    if (strncmp(argv[1], "--view-structure", 16)) {
        return;
    }
    ViewStructure* view = zox_getm(e, ViewStructure);
    const char* option = argv[1] + 16;
    if (!option[0]) {
        snprintf(view->kinds, sizeof(view->kinds), "%s", argv[2]);
        zox_time_step = view_step;
        zox_add(e, ViewStructures);
        zox_enable(zox_id(view_structure_system));
    } else if (!strcmp(option, "-out")) {
        snprintf(view->out, sizeof(view->out), "%s", argv[2]);
    } else if (!strcmp(option, "-panel")) {
        snprintf(view->panels, sizeof(view->panels), "%s", argv[2]);
    } else if (!strcmp(option, "-seed")) {
        view->seed = int_max(1, atoi(argv[2]));
    } else if (!strcmp(option, "-time")) {
        view->hour = atof(argv[2]);
    } else if (!strcmp(option, "-day")) {
        view->day = atof(argv[2]);
    } else if (!strcmp(option, "-live")) {
        view->live = atof(argv[2]);
    } else if (!strcmp(option, "-turn")) {
        view->turn = 1;
    } else {
        view->town = 1;
    }
}

static void spawn_view_structure(ecs* world) {
    zoxd(ViewStructure);
    zoxd_tag(ViewStructures);
    // off till its launch argument asks for a run
    zox_system_1(
        view_structure_system,
        zoxp_dbg_end,
        [out] towns.ViewStructure,
        [none] towns.ViewStructures
    );
    zox_disable(zox_id(view_structure_system));
    static const char* launch_args[] = { "--view-structure", "--view-structure-out", "--view-structure-seed", "--view-structure-time",
        "--view-structure-day", "--view-structure-turn", "--view-structure-town", "--view-structure-panel",
        "--view-structure-live" };
    spawn_launch_args(world, zox_lookup(world, "towns"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    const entity e = zox_new();
    zox_set_name(e, "view_structure");
    zox_set(e, ViewStructure, { .out = ".", .seed = 1, .hour = 12 });
}
