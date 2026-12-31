// tst: npc_walks, npcs going to a point 12 metres off by today's way (npc_move_system) and others, many walks of each
//  - bare: no bodies, no game. A lane a walk, all at once, in a terrain of their own: nothing between, a post, a wall, a corner
//    (a wall with a side to get caught in), someone standing there, someone coming (they meet halfway), then the same with a
//    doorway a block wide between, last one off to the side of a doorway they go to by the search's own way
//  - moved by the game's own systems, a sixtieth of a second a frame
//  - logs who got there and how long it took, and what one sees: touching walls and others, pushing them about, going
//    sideways, turning, standing
//  - run: bash bsh/tst.sh npc_walks_today --release
#define walk_lanes 200
#define walk_seconds 40
#define walk_dt (1.0 / 60)
#define walk_block zox_tst_tc_scale
#define walk_lane_wide 16           // blocks, a chunk
#define walk_lane_long 32
#define walk_across 16              // the block of its length what's in the way is at
#define walk_floor 2                // blocks deep
#define walk_door 8                 // the block across that's open
#define walk_radius 0.2f
#define walk_door_waits 9.0f        // seconds till who stands in the doorway goes on

typedef enum { walk_nothing, walk_post, walk_wall, walk_corner, walk_stands, walk_meets, walk_meets_alike, walk_through, walk_door_stands,
    walk_door_meets, walk_door_alike, walk_door_aside, walk_grounds } walk_ground;
static const char* walk_ground_names[] = { "nothing", "a post", "a wall", "a corner", "someone standing", "someone coming", "two alike",
    "a doorway", "one standing in it", "one coming through", "two alike through",
    "a doorway aside" };

typedef struct {
    float start, goal;              // metres across its lane
    int post, shift, side;          // blocks across it, the wall's, which end of it has the corner's
    float off, late, speed, speed_other;
} walk_lane;

static inline float walk_random(uint* seed, float most) {
    return (seed_next(seed) / 4294967296.0f * 2 - 1) * most;
}

static walk_lane walk_lane_of(int lane, int ground) {
    lane %= walk_lanes;
    uint seed = position_seed(666, (int3) { lane, ground, 0 });
    walk_lane l;
    l.start = (walk_door + 0.5f) * walk_block + walk_random(&seed, 0.75f);
    l.goal = (walk_door + 0.5f) * walk_block + walk_random(&seed, 0.75f);
    l.post = (int) floorf((l.start + l.goal) / 2 / walk_block);
    l.shift = (int) floorf(walk_random(&seed, 1.5f) + 0.5f);
    l.side = walk_random(&seed, 1) < 0 ? -1 : 1;
    if (ground == walk_door_aside) {
        l.start = walk_door * walk_block + walk_random(&seed, 3);
    }
    l.off = walk_random(&seed, 0.2f);
    l.late = walk_random(&seed, 0.5f);
    l.speed = 1 + walk_random(&seed, 0.1f);
    l.speed_other = 1 + walk_random(&seed, 0.1f);
    return l;
}

// how far off its wall it starts, and how far to its side: by a doorway it has to turn into it
static inline float walk_start_off(int ground) {
    return ground == walk_door_aside ? 2.5f : 6;
}

static inline byte walk_has_door(int ground) {
    return ground >= walk_through;
}

static byte walk_is_solid(const int3 block) {
    if (block.y < walk_floor) {
        return 1;
    }
    const int lane = block.x >> 4, ground = block.z >> 5, x = block.x & (walk_lane_wide - 1), z = block.z & (walk_lane_long - 1);
    if (block.y >= walk_floor + 4) {
        return 0;
    }
    if (!x || !z) {
        return 1;
    }
    if (walk_has_door(ground)) {
        return z == walk_across && x != walk_door;
    }
    if (ground < walk_post || ground > walk_corner || z > walk_across || z < walk_across - 3) {
        return 0;
    }
    const walk_lane l = walk_lane_of(lane, ground);
    if (ground == walk_post) {
        return z == walk_across && x == l.post;
    }
    const int off = x - l.post - l.shift;
    return z == walk_across ? off >= -2 && off <= 2 : ground == walk_corner && off == l.side * 2;
}

static float3 walk_place(int lane, int ground, float x, float z) {
    return (float3) { lane * walk_lane_wide * walk_block + x, walk_floor * walk_block + 0.49f, ground * walk_lane_long * walk_block + z };
}

typedef struct {
    entity e, other;            // the one in its way
    int lane, ground;
    float t, time;              // seconds it's gone, and took, -1 it's not there
    float3 stood;               // where the other began
    float wall, touched;        // seconds it touched one, and the other
    float shoved;               // metres one that stands was pushed
    float sideways, still, turned;
    int swings;                 // turns of 20 degrees one way, then the other
    float yaw, swing;
    byte gone;                  // who stood in the doorway went on
} walk_walker;

typedef struct {
    int there, walks;
    float time, slowest, wall, touched, shoved, sideways, still, turned, swings;
} walk_sums;

typedef enum { walk_today, walk_round, walk_brain } walk_by;

// weights: a brain's, if it's to have one
static entity walk_spawn(ecs* world, entity terrain, walk_by by, const float* weights) {
    const entity e = zox_new();
    zox_tst_loose_stand(world, e, walk_place(0, 0, 0, 0), (float3) { walk_radius, 0.49f, walk_radius }, 60);
    zox_add(e, Character);
    zox_add(e, Npc);
    zox_set_link(world, e, TerrainLink, terrain);
    zox_setv(e, Behaviour, zox_behaviour_idle);
    zox_setv(e, TargetPosition, float3_zero);
    zox_setv(e, MoveToBuffer, default_npc_follow_distance);
    zox_setv(e, MoveDirection, float3_zero);
    zox_setv(e, FaceDirection, float3_zero);
    zox_setv(e, CharacterSpeed, 1);
    zox_setv(e, ChunkPosition, int3_zero);
    zox_add(e, LinkChunk);
    if (by == walk_round) {
        zox_set(e, WayRound, { 0 });
    } else if (by == walk_brain) {
        zox_setm(spawn_steer_brain(world, e, weights), ClockDelta, (float) walk_dt);
    }
    return e;
}

static void walk_despawn_both(ecs* world, walk_walker* w) {
    zox_delete(w->e);
    if (w->other) {
        zox_delete(w->other);
    }
    w->e = w->other = 0;
}

// stood somewhere, on its way nowhere
static void walk_put(ecs* world, entity e, float3 at, float speed, float yaw) {
    zox_setv(e, Position3D, at);
    zox_setv(e, Rotation3D, quaternion_from_euler((float3) { 0, yaw, 0 }));
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, TargetPosition, at);
    zox_setv(e, MoveDirection, float3_zero);
    zox_setv(e, FaceDirection, float3_zero);
    zox_setv(e, CharacterSpeed, speed);
    zox_setv(e, Behaviour, zox_behaviour_idle);
    zox_remove(e, PathWaypoints);
    if (zox_has(e, WaySteered)) {
        zox_set(e, WaySteered, { .patience = zox_get(e, WaySteered)->patience });
    }
    if (zox_has(e, WayRound)) {
        zox_set(e, WayRound, { 0 });
    }
}

static void walk_go(ecs* world, entity e, const float3* points, int count) {
    PathWaypoints way = { 0 };
    for (int i = 0; i < count; i++) {
        add_to_PathWaypoints(&way, points[i]);
    }
    zox_set_ptr(e, PathWaypoints, way);
    dispose_PathWaypoints(&way);
    zox_setv(e, Behaviour, zox_behaviour_path);
}

#define walk_middle ((walk_across + 0.5f) * walk_block)
#define walk_gate ((walk_door + 0.5f) * walk_block)

// by the way the search finds, as an npc has it
static void walk_search(ecs* world, entity e, float3 goal) {
    NaviReader reader = navi_reader(world, zox_get_link(world, e, TerrainLink));
    const float3 half = zox_getv(e, Bounds3D);
    const int3 from = navi_feet(zox_getv(e, Position3D), half, reader.scale), to = navi_feet(goal, half, reader.scale);
    PathPlaces places = { 0 };
    PathWaypoints way = { 0 };
    navi_path_begin(&reader, from, &places);
    const int last = navi_path_search(&reader, to, navi_path_most, navi_path_most, &places);
    if (last >= 0) {
        navi_path_way(&reader, from, to, half.x / reader.scale, &places, last, &way);
    }
    zox_set_ptr(e, PathWaypoints, way);
    zox_setv(e, Behaviour, zox_behaviour_path);
    dispose_PathPlaces(&places);
    dispose_PathWaypoints(&way);
}

// there, or back, through the doorway if there's one
static void walk_send(ecs* world, entity e, int lane, int ground, byte back) {
    const walk_lane l = walk_lane_of(lane, ground);
    float3 points[3];
    int count = 0;
    if (ground == walk_door_aside) {
        walk_search(world, e, walk_place(lane, ground, l.goal, walk_middle + 6));
        return;
    }
    if (walk_has_door(ground)) {
        points[count++] = walk_place(lane, ground, walk_gate, walk_middle + (back ? 1 : -1));
        points[count++] = walk_place(lane, ground, walk_gate, walk_middle + (back ? -1 : 1));
    }
    points[count++] = walk_place(lane, ground, back ? l.start + l.off : l.goal, walk_middle + (back ? -6 : 6));
    walk_go(world, e, points, count);
}

static inline byte walk_has_stander(int ground) {
    return ground == walk_stands || ground == walk_door_stands;
}

static inline byte walk_has_other(int ground) {
    return walk_has_stander(ground) || ground == walk_meets || ground == walk_meets_alike || ground == walk_door_meets || ground == walk_door_alike;
}

// touching something solid beside it
static byte walk_at_wall(float3 at) {
    for (int i = 0; i < 8; i++) {
        const float angle = i * (float) M_PI / 4, reach = walk_radius + 0.02f;
        const float3 by = { at.x + cosf(angle) * reach, at.y, at.z + sinf(angle) * reach };
        if (walk_is_solid(real_position_to_block_position(by, walk_block))) {
            return 1;
        }
    }
    return 0;
}

// both to where they start: what's kept of the walk begins
static void walk_begin(ecs* world, walk_walker* w, int lane, int ground) {
    const walk_lane l = walk_lane_of(lane, ground);
    const entity e = w->e, other = w->other;
    *w = (walk_walker) { .e = e, .other = other, .lane = lane, .ground = ground, .time = -1 };
    walk_put(world, e, walk_place(lane, ground, l.start, walk_middle - walk_start_off(ground)), l.speed, l.off * 2);
    walk_send(world, e, lane, ground, 0);
    if (!other) {
        return;
    }
    const byte stands = walk_has_stander(ground);
    w->stood = walk_place(lane, ground, stands ? walk_has_door(ground) ? walk_gate : (l.start + l.goal) / 2 + l.off / 2 : l.goal,
        stands ? walk_middle : walk_middle + 6 + l.late);
    walk_put(world, other, w->stood, l.speed_other, (float) M_PI + l.off * 2);
    if (!walk_has_other(ground)) {
        zox_setv(other, Position3D, float3_add(w->stood, (float3) { 0, 50 + lane, 0 }));      // out of the way, falling
    } else if (!stands) {
        walk_send(world, other, lane, ground, 1);
    }
}

// a frame of a walk, once all moved. 1 once it's there
static byte walk_step(ecs* world, walk_walker* w) {
    const float dt = walk_dt;
    if (w->time >= 0) {
        return 1;
    }
    w->t += dt;
    const float3 at = zox_getv(w->e, Position3D), velocity = zox_getv(w->e, Velocity3D);
    w->wall += walk_at_wall(at) ? dt : 0;
    if (w->other && walk_has_other(w->ground)) {
        const float3 by = zox_getv(w->other, Position3D);
        w->touched += float3_length((float3) { by.x - at.x, 0, by.z - at.z }) < walk_radius * 2 + 0.03f ? dt : 0;
        if (walk_has_stander(w->ground) && !w->gone) {
            w->shoved = float3_distance(w->stood, by);
        }
        if (w->ground == walk_door_stands && !w->gone && w->t > walk_door_waits) {
            w->gone = 1;
            const float3 points[] = { walk_place(w->lane, w->ground, walk_gate, walk_middle + 1),
                walk_place(w->lane, w->ground, walk_gate + 2 * walk_lane_of(w->lane, w->ground).side, walk_middle + 3) };
            walk_go(world, w->other, points, 2);
        }
    }
    const float3 goes = { velocity.x, 0, velocity.z };
    const float speed = float3_length(goes);
    const float3 faces = float4_rotate_float3(zox_getv(w->e, Rotation3D), (float3) { 0, 0, is_camera_positive_z ? 1 : -1 });
    w->still += speed < 0.2f ? dt : 0;
    w->sideways += speed >= 0.2f && float3_dot(faces, goes) < 0.8f * speed ? dt : 0;
    const float yaw = atan2f(faces.x, faces.z), turn = w->t > dt * 1.5f ? remainderf(yaw - w->yaw, 2 * M_PI) : 0;
    w->yaw = yaw;
    w->turned += fabsf(turn);
    const float was = fabsf(w->swing);
    w->swing = w->swing * turn < 0 ? turn : w->swing + turn;     // a turn one way, till it goes the other
    w->swings += fabsf(w->swing) > 0.35f && was <= 0.35f;
    if (!zox_has(w->e, PathWaypoints)) {
        w->time = w->t;
    }
    return w->time >= 0;
}

#define walk_systems 15
#define walk_costs 7        // the first of them, an npc's own

// costs: seconds each took is added, if they're wanted
static void walk_frame(ecs* world, double* costs) {
    const entity systems[walk_systems] = { 0, zox_id(wander_system), zox_id(path_follow_system), zox_id(way_round_system), zox_id(steer_sense_system), zox_id(steer_move_system),
        zox_id(npc_move_system), zox_id(character3_move_system), zox_id(loose3_system), zox_id(gravity3_system), zox_id(balance3_system),
        zox_id(friction3_system), zox_id(spin3_damped_system), zox_id(terrain_collision_system), zox_id(chunk_link_system) };
    zox_current_time += walk_dt;
    for (byte i = 0; i < walk_systems; i++) {
        const double began = get_time_ms();
        if (i) {
            zox_run(world, systems[i]);
        } else {
            neural_frame(world);
        }
        if (costs) {
            costs[i] += get_time_ms() - began;
        }
    }
}

// ground with its heat and its entities a chunk, wide by long chunks
static entity walk_ground_spawn(ecs* world, int wide, int length, zox_tst_tc_solid_fun is_solid) {
    int3* chunks = zox_malloc(wide * length * sizeof(int3));
    int count = 0;
    for (int x = 0; x < wide; x++) for (int z = 0; z < length; z++) {
        chunks[count++] = (int3) { x, 0, z };
    }
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, count, is_solid);
    const entity realm = zox_get_link(world, terrain, RealmLink);
    byte warm[16];
    memset(warm, navi_mild, sizeof(warm));
    for (int i = 0; i < count; i++) {
        const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, chunks[i]);
        zox_add(chunk, ChunkEntities);
        zox_set(chunk, VoxelNodeQueue, { 0 });
        zox_setv(chunk, RenderDistance, 0);
        NaviOctree heat = octree_leaf_init(navi_none);
        navi_build(world, terrain, realm, chunks[i], zox_tst_tc_depth, warm, &heat);
        zox_set_ptr(chunk, NaviOctree, heat);
        collapse_NaviOctree(&heat);
    }
    zox_free(chunks);
    return terrain;
}

static inline entity walk_terrain(ecs* world, int lanes) {
    return walk_ground_spawn(world, lanes, walk_grounds * 2, walk_is_solid);
}

static void walk_add(walk_sums* s, const walk_walker* w) {
    s->walks++;
    s->there += w->time >= 0;
    s->time += float_max(0, w->time);
    s->slowest = float_max(s->slowest, w->time);
    s->wall += w->wall;
    s->touched += w->touched;
    s->shoved += w->shoved;
    s->sideways += w->sideways;
    s->still += w->still;
    s->turned += w->turned;
    s->swings += w->swings;
}

static void walk_log(const char* by, const char* ground, const walk_sums* s) {
    const float n = int_max(1, s->walks), there = int_max(1, s->there);
    zox_log("[tst] [metric] %-10s %-20s there %3i of %3i in %5.1f s, slowest %5.1f | touched walls %4.1f s others %4.1f s, pushed one %4.2f m | sideways %4.1f s, stood %4.1f s, turned %4.0f degrees, swings %4.1f",
        by, ground, s->there, s->walks, s->time / there, s->slowest, s->wall / n, s->touched / n, s->shoved / n, s->sideways / n,
        s->still / n, s->turned / n * radians_to_degrees, s->swings / n);
}

// every ground walked once on so many lanes. weights: each lane's brain's
static void walk_lanes_once(ecs* world, entity terrain, walk_by by, int lanes, const float* const* weights, float seconds, walk_walker* walkers, double* costs) {
    const int count = lanes * walk_grounds;
    for (int i = 0; i < count; i++) {
        const int lane = i % lanes, ground = i / lanes;
        const byte alike = ground == walk_meets_alike || ground == walk_door_alike;
        const float* own = weights ? weights[lane] : NULL;
        walkers[i] = (walk_walker) { .e = walk_spawn(world, terrain, by, own),
            .other = walk_has_other(ground) ? walk_spawn(world, terrain, alike ? by : walk_today, own) : 0 };
        walk_begin(world, &walkers[i], lane, ground);
    }
    int left = count;
    for (float t = 0; t < seconds && left; t += walk_dt) {
        walk_frame(world, costs);
        for (int i = 0; i < count; i++) {
            if (walkers[i].e && walk_step(world, &walkers[i])) {
                walk_despawn_both(world, &walkers[i]);
                left--;
            }
        }
    }
    for (int i = 0; i < count; i++) {
        if (walkers[i].e) {
            walk_despawn_both(world, &walkers[i]);
        }
    }
}

static void walk_all(ecs* world, const char* name, walk_by by, const float* const* weights, walk_sums* sums) {
    const double was_time = zox_current_time, was_delta = zox_delta_time;
    zox_delta_time = walk_dt;
    const entity terrain = walk_terrain(world, walk_lanes);
    walk_walker* walkers = zox_malloc(walk_lanes * walk_grounds * sizeof(walk_walker));
    walk_lanes_once(world, terrain, by, walk_lanes, weights, walk_seconds, walkers, NULL);
    for (int ground = 0; ground < walk_grounds; ground++) {
        sums[ground] = (walk_sums) { 0 };
        for (int lane = 0; lane < walk_lanes; lane++) {
            walk_add(&sums[ground], &walkers[ground * walk_lanes + lane]);
        }
        walk_log(name, walk_ground_names[ground], &sums[ground]);
    }
    zox_free(walkers);
    zox_delete(terrain);
    zox_current_time = was_time;
    zox_delta_time = was_delta;
}

static void walks_today_check(ecs* world) {
    walk_sums sums[walk_grounds];
    walk_all(world, "today", walk_today, NULL, sums);
    zox_tst_check(sums[walk_nothing].there == walk_lanes, "[%i] of [%i] got there with nothing between", sums[walk_nothing].there, walk_lanes);
}

// it goes round people, in the open
static void walk_check_polite(const walk_sums* sums) {
    zox_tst_check(sums[walk_meets].touched < 0.05f * walk_lanes, "it walked into who came, [%f] s each", sums[walk_meets].touched / walk_lanes);
    zox_tst_check(sums[walk_stands].shoved < 0.05f * walk_lanes, "it pushed who stood [%f] m each", sums[walk_stands].shoved / walk_lanes);
}

static void walks_round_check(ecs* world) {
    walk_sums sums[walk_grounds];
    walk_all(world, "round", walk_round, NULL, sums);
    for (int i = 0; i < walk_grounds; i++) {
        zox_tst_check(sums[i].there == walk_lanes, "[%s]: [%i] of [%i] got there", walk_ground_names[i], sums[i].there, walk_lanes);
    }
    // straight at it, today's take 7.7 s at most
    zox_tst_check(sums[walk_door_aside].slowest < 9, "one took [%f] s by a doorway aside: it dithers there", sums[walk_door_aside].slowest);
    walk_check_polite(sums);
}

static void walks_brain_check(ecs* world) {
    const float* weights[walk_lanes];
    for (int i = 0; i < walk_lanes; i++) {
        weights[i] = steer_by_hand;
    }
    walk_sums sums[walk_grounds];
    walk_all(world, "brain", walk_brain, weights, sums);
    for (int i = 0; i < walk_grounds; i++) {
        zox_tst_check(i == walk_corner || walk_has_door(i) || sums[i].there == walk_lanes, "[%s]: [%i] of [%i] got there", walk_ground_names[i],
            sums[i].there, walk_lanes);
    }
    walk_check_polite(sums);
}

// what each system takes, a hundred npcs and a thousand on their way at once each way and who's in theirs, nothing else running
static void walks_costs_check(ecs* world) {
    enum { most = 91, seconds = 5 };
    static const char* const names[walk_systems] = { "brains", "wander", "path", "round", "sense", "steer", "npc move", "move", "loose", "gravity", "balance",
        "friction", "spin", "terrain", "chunks" };
    static const char* const by[] = { "today", "round", "brain" };
    const double was_time = zox_current_time, was_delta = zox_delta_time;
    zox_delta_time = walk_dt;
    const entity terrain = walk_terrain(world, most);
    const float* weights[most];
    for (int i = 0; i < most; i++) {
        weights[i] = steer_by_hand;
    }
    for (byte n = 0; n < 2 * (walk_brain + 1); n++) {
        const byte k = n % (walk_brain + 1);
        const int lanes = n > walk_brain ? most : 9;
        walk_walker walkers[most * walk_grounds];
        double costs[walk_systems] = { 0 };
        walk_lanes_once(world, terrain, k, lanes, k == walk_brain ? weights : NULL, seconds, walkers, costs);
        for (int i = 0; i < walk_costs; i++) {
            zox_log("[tst] [metric] %-6s [%i] on their way: %-9s [%.1f] us a frame", by[k], lanes * walk_grounds, names[i], costs[i] * 1000 * walk_dt / seconds);
        }
    }
    zox_delete(terrain);
    zox_current_time = was_time;
    zox_delta_time = was_delta;
}

// its weights as they are now, as spawn_steer_brain takes them
static void walk_brain_weights(ecs* world, entity brain, float* weights) {
    const ordered_children neurons = zox_get_ordered_children(world, brain);
    for (int i = steer_senses; i < neurons.length; i++) {
        const NeuronLinks* links = zox_get(neurons.value[i], NeuronLinks);
        for (int j = 0; j < links->length; j++) {
            *weights++ = links->value[j].weight;
        }
        *weights++ = zox_getv(neurons.value[i], NeuronBias);
    }
}

// npc_walks_learn: brains that know nothing learn as they walk, each 2,000 walks one after another, then the 200 walks by what they learnt
static void walks_learn_check(ecs* world) {
    enum { pupils = 10, own_lanes = 20, walks = 2000, look = 250 };
    // the easy first, all of them by half of its walks
    static const byte school[walk_grounds] = { walk_nothing, walk_through, walk_stands, walk_post, walk_meets, walk_meets_alike, walk_wall, walk_corner,
        walk_door_meets, walk_door_alike, walk_door_stands, walk_door_aside };
    const double was_time = zox_current_time, was_delta = zox_delta_time;
    zox_delta_time = walk_dt;
    const entity terrain = walk_terrain(world, pupils * own_lanes);
    walk_walker walkers[pupils];
    uint seeds[pupils];
    int walked[pupils] = { 0 }, looked = 0, left = pupils;
    walk_sums sums = { 0 };
    float learnt[pupils][steer_weights];
    for (int p = 0; p < pupils; p++) {
        seeds[p] = seed_stream(p + 1, 11);
        for (int i = 0; i < steer_weights; i++) {
            learnt[p][i] = walk_random(&seeds[p], i < (steer_senses + 1) * steer_between ? 0.1f : 0.3f);
        }
        walkers[p] = (walk_walker) { .e = walk_spawn(world, terrain, walk_brain, learnt[p]), .other = walk_spawn(world, terrain, walk_today, NULL) };
        const entity brain = zox_get_link(world, walkers[p].e, BrainLink);
        zox_setv(brain, NeuronRate, 0.002f);
        zox_setv(brain, TraceFade, 0.96f);
        zox_setm(brain, Seed, seed_stream(p + 1, 12));
        walk_begin(world, &walkers[p], p * own_lanes, 0);
    }
    while (left) {
        walk_frame(world, NULL);
        for (int p = 0; p < pupils; p++) {
            // a hopeless one ends before the old way helps it, which teaches it nothing
            if (walked[p] == walks || (!walk_step(world, &walkers[p]) && walkers[p].t < 20 && zox_get(walkers[p].e, WaySteered)->stuck < 5)) {
                continue;
            }
            walk_add(&sums, &walkers[p]);
            walked[p]++;
            left -= walked[p] == walks;
            walk_begin(world, &walkers[p], p * own_lanes + seed_next(&seeds[p]) % own_lanes,
                school[seed_next(&seeds[p]) % int_min(walk_grounds, 1 + walked[p] * walk_grounds * 2 / walks)]);
            if (sums.walks == look * pupils) {
                looked += look;
                char name[32];
                snprintf(name, sizeof(name), "by %i walks", looked);
                walk_log("learning", name, &sums);
                sums = (walk_sums) { 0 };
            }
        }
    }
    for (int p = 0; p < pupils; p++) {
        walk_brain_weights(world, zox_get_link(world, walkers[p].e, BrainLink), learnt[p]);
        walk_despawn_both(world, &walkers[p]);
    }
    zox_delete(terrain);
    zox_current_time = was_time;
    zox_delta_time = was_delta;
    const float* weights[walk_lanes];
    for (int i = 0; i < walk_lanes; i++) {
        weights[i] = learnt[i % pupils];
    }
    walk_sums after[walk_grounds];
    walk_all(world, "learnt", walk_brain, weights, after);
    // one that knows nothing gets there too, late: the old way helps it on each time it is stuck
    const float took = after[walk_nothing].time / int_max(1, after[walk_nothing].there);
    zox_tst_check(after[walk_nothing].there >= walk_lanes * 0.95f && took < 12, "[%i] of [%i] get there with nothing between, in [%f] s",
        after[walk_nothing].there, walk_lanes, took);
}

static void zox_tst_add_walks(const char* name, void (*check)(ecs*)) {
    zox_tst_add(name, zox_tst_maths_ready, check, 400);
    zox_tst_set_setup(name, NULL, 1);
    zox_tst_set_manual(name);
}

static void zox_tsts_walks(void) {
    zox_tst_add_walks("npc_walks_today", walks_today_check);
    zox_tst_add_walks("npc_walks_round", walks_round_check);
    zox_tst_add_walks("npc_walks_brain", walks_brain_check);
    zox_tst_add_walks("npc_walks_learn", walks_learn_check);
    zox_tst_add_walks("npc_walks_costs", walks_costs_check);
}
