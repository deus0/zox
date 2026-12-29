// tst: npc_wanders_cross, who wanders goes round who else does (wander_system, way_round_system)
//  - bare: 100 pairs on flat ground (walks.c), each two heading for the same spot from any two sides, moved by the game's own systems,
//    a sixtieth of a second a frame
//  - the same pairs without WayRound do walk into each other
//  - run: bash bsh/tst.sh npc_wanders_cross
//  tst: npc_wanders_costs, what it takes for 100 and 1,000 about a town, 100 in one chunk, and 100 there who stand
//  - run: bash bsh/tst.sh npc_wanders_costs --release
#define wander_pairs 100
#define wander_side 10              // of them a side, a chunk each
#define wander_off 2.2f             // metres from where they'd meet each starts
#define wander_margin 1             // chunks of ground round them all
#define wander_most 1024

static byte wander_is_solid(const int3 block) {
    return block.y < walk_floor;
}

static entity wander_spawn(ecs* world, entity terrain, float3 at, float yaw, float speed, byte rounds) {
    const entity e = walk_spawn(world, terrain, rounds ? walk_round : walk_today, NULL);
    walk_put(world, e, at, speed, yaw);
    zox_setv(e, TargetPosition, float3_add(at, (float3) { sinf(yaw) * 5, 0, cosf(yaw) * 5 }));
    zox_setv(e, Behaviour, zox_behaviour_wander);
    zox_setv(e, ClockDelta, walk_dt);
    return e;
}

static inline float3 wander_middle(int x, int z) {
    const float chunk = 16 * walk_block;
    return (float3) { (x + wander_margin + 0.5f) * chunk, walk_floor * walk_block + 0.49f, (z + wander_margin + 0.5f) * chunk };
}

// as far off as it began, going away from there
static byte wander_is_past(ecs* world, entity e, float3 middle) {
    const float3 off = float3_sub(zox_getv(e, Position3D), middle);
    return float3_dot(off, zox_getv(e, Velocity3D)) > 0 && float3_length((float3) { off.x, 0, off.z }) > wander_off;
}

// seconds each pair touches as it crosses, and how many do at all
static float wander_cross(ecs* world, byte rounds, int* touching) {
    const entity terrain = walk_ground_spawn(world, wander_side + wander_margin * 2, wander_side + wander_margin * 2, wander_is_solid);
    entity pairs[wander_pairs][2];
    float touched[wander_pairs] = { 0 }, sum = 0;
    for (int i = 0; i < wander_pairs; i++) {
        uint seed = position_seed(777, (int3) { i, 0, 0 });
        const float yaw = walk_random(&seed, (float) M_PI), across = (float) M_PI * (0.25f + 0.75f * fabsf(walk_random(&seed, 1)));
        const float yaws[] = { yaw, yaw + across };
        const float speed = 1 + walk_random(&seed, 0.1f);
        for (byte k = 0; k < 2; k++) {
            const float3 back = { sinf(yaws[k]) * wander_off, 0, cosf(yaws[k]) * wander_off };
            pairs[i][k] = wander_spawn(world, terrain, float3_sub(wander_middle(i % wander_side, i / wander_side), back), yaws[k], speed, rounds);
        }
    }
    // till each pair is as far past where they'd meet as they began before it
    byte past[wander_pairs] = { 0 };
    int left = wander_pairs;
    while (left) {
        walk_frame(world, NULL);
        for (int i = 0; i < wander_pairs; i++) {
            const float3 off = float3_sub(zox_getv(pairs[i][0], Position3D), zox_getv(pairs[i][1], Position3D));
            touched[i] += float3_length((float3) { off.x, 0, off.z }) < walk_radius * 2 + 0.02f ? (float) walk_dt : 0;
            const float3 middle = wander_middle(i % wander_side, i / wander_side);
            const byte gone = !past[i] && wander_is_past(world, pairs[i][0], middle) && wander_is_past(world, pairs[i][1], middle);
            past[i] |= gone;
            left -= gone;
        }
    }
    *touching = 0;
    for (int i = 0; i < wander_pairs; i++) {
        *touching += touched[i] > 0;
        sum += touched[i];
        zox_delete(pairs[i][0]);
        zox_delete(pairs[i][1]);
    }
    zox_delete(terrain);
    return sum / wander_pairs;
}

static void wanders_cross_check(ecs* world) {
    const double was_time = zox_current_time, was_delta = zox_delta_time;
    zox_delta_time = walk_dt;
    int straight, round;
    const float into = wander_cross(world, 0, &straight), by = wander_cross(world, 1, &round);
    zox_current_time = was_time;
    zox_delta_time = was_delta;
    zox_log("[tst] [metric] of [%i] pairs crossing [%i] touch, [%.2f] s each. Going round each other [%i], [%.3f] s", wander_pairs, straight, into, round, by);
    zox_tst_check(straight > wander_pairs / 2, "only [%i] of [%i] pairs touch going straight, they don't cross", straight, wander_pairs);
    zox_tst_check(!round, "[%i] of [%i] pairs touch, [%.3f] s each", round, wander_pairs, by);
}

typedef struct {
    const char* name;
    int count, side;        // of them, and chunks a side they're over
    byte stands;
} wander_crowd;

static void wander_time(ecs* world, const wander_crowd* crowd, byte rounds) {
    enum { again = 5, frames = 60 };        // seconds: put back each, or a chunk's crowd would be gone over the ground round it
    static const char* const names[walk_costs] = { NULL, "wander", NULL, "round", NULL, NULL, "npc move" };
    const int chunks = crowd->side + wander_margin * 2, line = (int) ceilf(sqrtf(crowd->count));
    const entity terrain = walk_ground_spawn(world, chunks, chunks, wander_is_solid);
    entity e[wander_most];
    double costs[walk_systems] = { 0 };
    const float apart = crowd->side * 16 * walk_block / line, corner = wander_margin * 16 * walk_block;
    for (int s = 0; s < again; s++) {
        for (int i = 0; i < crowd->count; i++) {
            uint seed = position_seed(888, (int3) { i, s, 0 });
            const float3 at = { corner + (i % line + 0.5f) * apart, walk_floor * walk_block + 0.49f, corner + (i / line + 0.5f) * apart };
            e[i] = wander_spawn(world, terrain, at, walk_random(&seed, (float) M_PI), 1, rounds);
            if (crowd->stands) {
                zox_setv(e[i], Behaviour, zox_behaviour_idle);
            }
        }
        for (int f = 0; f < frames; f++) {
            walk_frame(world, f ? costs : NULL);        // the first links them to their chunks
        }
        for (int i = 0; i < crowd->count; i++) {
            zox_delete(e[i]);
        }
    }
    for (int i = 0; i < walk_costs; i++) {
        if (names[i]) {
            zox_log("[tst] [metric] %-5s %-22s %-9s [%.1f] us a frame", rounds ? "round" : "off", crowd->name, names[i], costs[i] * 1000 / (again * (frames - 1)));
        }
    }
    zox_delete(terrain);
}

static void wanders_costs_check(ecs* world) {
    static const wander_crowd crowds[] = { { "100 about a town", 100, 10, 0 }, { "1000 about a town", 1000, 32, 0 }, { "100 in a chunk", 100, 1, 0 },
        { "100 in a chunk stand", 100, 1, 1 }, { "100 far apart", 100, 30, 0 } };
    const double was_time = zox_current_time, was_delta = zox_delta_time;
    zox_delta_time = walk_dt;
    for (int i = 0; i < (int) (sizeof(crowds) / sizeof(crowds[0])); i++) {
        wander_time(world, &crowds[i], 0);
        wander_time(world, &crowds[i], 1);
    }
    zox_current_time = was_time;
    zox_delta_time = was_delta;
}

static void zox_tsts_wanders(void) {
    zox_tst_add_walks("npc_wanders_cross", wanders_cross_check);
    zox_tst_add_walks("npc_wanders_costs", wanders_costs_check);
}
