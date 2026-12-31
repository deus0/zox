// tst: perf_block_health, many blocks hit at once, their healths linked to their voxels, timed over rounds (a perf test)
//  - bare: the manual chunk3 parent fixture, a block at every other voxel of a chunk (256 of them), its realm with a health stat that heals
//  - a round: every block hit (a health of its own linked), hit again (found by its link, the same health lower), then
//    every one broken, but in the last round half are left to heal: a broken one and a healed one let their link go
//    each its own way (sys/block_damage.c, remove_block_health)
//  - run: bash bsh/tst.sh perf_block_health --release
// tst: block_health_stress, the same over 4 chunks of the top layer (1024 blocks, a stress test)
//  - every health found again, none doubled, no link or health left once all are broken or healed, no healed block lost,
//    no frame past zox_tst_bhs_frame_cap
//  - run: bash bsh/tst.sh block_health_stress
#define zox_tst_bhs_chunks_max 4
#define zox_tst_bhs_side 8          // blocks along x and z in a chunk, every other voxel
#define zox_tst_bhs_layers 4
#define zox_tst_bhs_per_chunk (zox_tst_bhs_side * zox_tst_bhs_side * zox_tst_bhs_layers)
#define zox_tst_bhs_max (zox_tst_bhs_chunks_max * zox_tst_bhs_per_chunk)
#define zox_tst_bhs_rounds_max 4
#define zox_tst_bhs_full 100.0f     // a block's health
#define zox_tst_bhs_hit 0.5f         // two of them heal in 4 seconds (0.25 a second)
#define zox_tst_bhs_frame_cap 4000.0    // ms, the slowest frame a stress round may take (debug builds)
enum { zox_tst_bhs_place, zox_tst_bhs_first, zox_tst_bhs_again, zox_tst_bhs_break, zox_tst_bhs_phases };
static const char* zox_tst_bhs_names[zox_tst_bhs_phases] = { "place", "hit", "hit_again", "break" };
static int zox_tst_bhs_chunks = 1, zox_tst_bhs_rounds = zox_tst_bhs_rounds_max;
static byte zox_tst_bhs_stress = 0, zox_tst_bhs_phase = 0, zox_tst_bhs_waits = 0, zox_tst_bhs_done = 0;
static int zox_tst_bhs_round = 0, zox_tst_bhs_frames = 0;
static double zox_tst_bhs_begin = 0, zox_tst_bhs_last = 0, zox_tst_bhs_slowest = 0;
static double zox_tst_bhs_ms[zox_tst_bhs_phases][zox_tst_bhs_rounds_max];
static entity zox_tst_bhs_healths[zox_tst_bhs_max];
static float zox_tst_bhs_values[zox_tst_bhs_max];

static int zox_tst_bhs_none[2];     // healths and cracks before any hit: their prefabs

static inline int zox_tst_bhs_healths_count(ecs* world) {
    return zox_count_types(WorldBlock) - zox_tst_bhs_none[0];
}

static inline int zox_tst_bhs_count(void) {
    return zox_tst_bhs_chunks * zox_tst_bhs_per_chunk;
}

// the last round's every other block is left to heal
static inline byte zox_tst_bhs_heals(int i) {
    return zox_tst_bhs_round == zox_tst_bhs_rounds - 1 && i % 2;
}

static inline entity zox_tst_bhs_chunk(ecs* world, int i) {
    const int c = i / zox_tst_bhs_per_chunk;
    return zox_tst_chunk_at(world, zox_tst_bhs_chunks == 1 ? (int3) { 0, 1, 0 } : (int3) { c / 3 - 1, 1, c % 3 - 1 });
}

static inline byte3 zox_tst_bhs_at(int i) {
    const int v = i % zox_tst_bhs_per_chunk;
    return (byte3) { v % 8 * 2, 2 + v / 64 * 2, v / 8 % 8 * 2 };
}

static inline ushort zox_tst_bhs_block(ecs* world, int i) {
    const entity chunk = zox_tst_bhs_chunk(world, i);
    return chunk_voxel(chunk_voxels_of(world, chunk), zox_getv(chunk, NodeDepth), zox_tst_bhs_at(i));
}

static inline entity zox_tst_bhs_linked(ecs* world, int i) {
    return chunk_voxel_link(world, zox_tst_bhs_chunk(world, i), zox_tst_bhs_at(i));
}

// a block's health, -1 without one linked
static inline float zox_tst_bhs_value(ecs* world, int i) {
    const entity health = zox_tst_bhs_linked(world, i);
    const entity stat = zox_valid(health) && zox_has(health, WorldBlock) ? block_health_stat(world, health) : 0;
    return zox_valid(stat) ? zox_getv(stat, StatValue) : -1;
}

static void zox_tst_bhs_damage(ecs* world, int i, float damage) {
    a_BlockDamageQueue(zox_getm(zox_tst_bhs_chunk(world, i), BlockDamageQueue),
        (BlockDamageUpdate) { .position = zox_tst_bhs_at(i), .damage = damage, .normal = { 0, 1, 0 } });
}

static void zox_tst_bhs_start(ecs* world) {
    const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
    if (!zox_tst_bhs_round && zox_tst_bhs_phase == zox_tst_bhs_place) {
        const entity meta = zox_get(zox_tst_chunks_realm, BlockLinks)->value[solid - 1];
        zox_setv(meta, BlockHealth, ((float2) { zox_tst_bhs_full, zox_tst_bhs_full }));
        zox_tst_solid_model(world, zox_tst_chunks_realm, meta);
        zox_tst_realm_health(world, zox_tst_chunks_realm);
    }
    for (int i = 0; i < zox_tst_bhs_count(); i++) {
        if (zox_tst_bhs_phase == zox_tst_bhs_place) {
            a_VoxelNodeQueue(zox_getm(zox_tst_bhs_chunk(world, i), VoxelNodeQueue),
                (VoxelNodeUpdate) { .value = solid, .position = zox_tst_bhs_at(i) });
        } else if (zox_tst_bhs_phase != zox_tst_bhs_break) {
            zox_tst_bhs_damage(world, i, zox_tst_bhs_hit);
        } else if (!zox_tst_bhs_heals(i)) {
            zox_tst_bhs_damage(world, i, zox_tst_bhs_full * 2);
        }
    }
    zox_tst_bhs_begin = get_time_ms();
    zox_tst_bhs_frames = 0;
    zox_tst_bhs_waits = 1;
}

// is this phase done for a block
static byte zox_tst_bhs_block_done(ecs* world, int i) {
    const float value = zox_tst_bhs_value(world, i);
    if (zox_tst_bhs_phase == zox_tst_bhs_place) {
        return zox_tst_bhs_block(world, i) != 0;
    }
    if (zox_tst_bhs_phase == zox_tst_bhs_first) {
        return value > 0;
    }
    if (zox_tst_bhs_phase == zox_tst_bhs_again) {
        return value > 0 && value < zox_tst_bhs_values[i];
    }
    return zox_tst_bhs_heals(i) || (!zox_tst_bhs_block(world, i) && !zox_tst_bhs_linked(world, i) &&
        !zox_valid(zox_tst_bhs_healths[i]));
}

static void zox_tst_bhs_phase_done(ecs* world) {
    const int count = zox_tst_bhs_count();
    zox_tst_bhs_ms[zox_tst_bhs_phase][zox_tst_bhs_round] = get_time_ms() - zox_tst_bhs_begin;
    int other = 0;
    for (int i = 0; i < count; i++) {
        if (zox_tst_bhs_phase == zox_tst_bhs_first) {
            zox_tst_bhs_healths[i] = zox_tst_bhs_linked(world, i);
            zox_tst_bhs_values[i] = zox_tst_bhs_value(world, i);
        } else if (zox_tst_bhs_phase == zox_tst_bhs_again) {
            other += zox_tst_bhs_linked(world, i) != zox_tst_bhs_healths[i];
        }
    }
    zox_tst_check(!other, "round [%i]: [%i] blocks of [%i] had another health on their second hit", zox_tst_bhs_round, other, count);
    if (zox_tst_bhs_phase == zox_tst_bhs_first || zox_tst_bhs_phase == zox_tst_bhs_again) {
        const int healths = zox_tst_bhs_healths_count(world);
        zox_tst_check(healths == count, "round [%i] %s: [%i] healths for [%i] blocks", zox_tst_bhs_round,
            zox_tst_bhs_names[zox_tst_bhs_phase], healths, count);
    }
    zox_tst_bhs_waits = 0;
    if (++zox_tst_bhs_phase == zox_tst_bhs_phases && zox_tst_bhs_round < zox_tst_bhs_rounds - 1) {
        zox_tst_bhs_phase = zox_tst_bhs_place;
        zox_tst_bhs_round++;
    }
}

static byte zox_tst_bhs_ready(ecs* world) {
    if (!zox_tst_bhs_none[0]) {
        zox_tst_bhs_none[0] = zox_count_types(WorldBlock);
        zox_tst_bhs_none[1] = zox_count_types(VoxCracks);
    }
    const double now = get_time_ms();
    if (zox_tst_bhs_last && zox_tst_bhs_waits) {
        zox_tst_bhs_slowest = now - zox_tst_bhs_last > zox_tst_bhs_slowest ? now - zox_tst_bhs_last : zox_tst_bhs_slowest;
    }
    zox_tst_bhs_last = now;
    zox_tst_progress(zox_tst_bhs_round * 100000 + zox_tst_bhs_phase * 10000 + zox_tst_bhs_frames++);
    if (zox_tst_bhs_phase == zox_tst_bhs_phases) {
        zox_tst_waiting = "the blocks left healed, their healths gone";
        zox_tst_bhs_done = !zox_tst_bhs_healths_count(world);
        return zox_tst_bhs_done;
    }
    if (!zox_tst_bhs_waits) {
        // a round starts settled, the last one's cracks popped; its hits follow each other
        if (zox_tst_bhs_phase <= zox_tst_bhs_first && (!zox_tst_chunk3_parent_ready(world) || zox_count_types(VoxCracks) != zox_tst_bhs_none[1])) {
            return 0;
        }
        zox_tst_bhs_start(world);
        return 0;
    }
    zox_tst_waiting = zox_tst_bhs_names[zox_tst_bhs_phase];
    for (int i = 0; i < zox_tst_bhs_count(); i++) {
        if (!zox_tst_bhs_block_done(world, i)) {
            return 0;
        }
    }
    zox_tst_bhs_phase_done(world);
    return 0;
}

static void zox_tst_bhs_check(ecs* world) {
    zox_tst_check(zox_tst_bhs_done, "it stopped at round [%i] in [%s], [%i] healths left", zox_tst_bhs_round,
        zox_tst_bhs_phase < zox_tst_bhs_phases ? zox_tst_bhs_names[zox_tst_bhs_phase] : "heal", zox_tst_bhs_healths_count(world));
    if (!zox_tst_bhs_done) {
        return;
    }
    int linked = 0, lost = 0, kept = 0;
    for (int i = 0; i < zox_tst_bhs_count(); i++) {
        const byte block = zox_tst_bhs_block(world, i) != 0;
        linked += zox_tst_bhs_linked(world, i) != 0;
        lost += zox_tst_bhs_heals(i) && !block;
        kept += !zox_tst_bhs_heals(i) && block;
    }
    zox_tst_check(!linked, "[%i] links left", linked);
    zox_tst_check(!lost, "[%i] healed blocks lost", lost);
    zox_tst_check(!kept, "[%i] broken blocks still there", kept);
    zox_log("[tst] [metric] [%i] blocks a round, [%i] rounds", zox_tst_bhs_count(), zox_tst_bhs_rounds);
    char what[64];
    for (byte p = 0; p < zox_tst_bhs_phases; p++) {
        snprintf(what, sizeof(what), "%s_ms", zox_tst_bhs_names[p]);
        zox_tst_perf_rounds(what, zox_tst_bhs_ms[p], zox_tst_bhs_rounds, "ms");
    }
    zox_tst_perf("slowest_frame_ms", zox_tst_bhs_slowest, "ms");
    zox_tst_check(!zox_tst_bhs_stress || zox_tst_bhs_slowest <= zox_tst_bhs_frame_cap, "a frame took [%.0f]ms, over [%.0f]",
        zox_tst_bhs_slowest, zox_tst_bhs_frame_cap);
}

static void zox_tst_bhs_stress_setup() {
    zox_tst_bhs_stress = 1;
    zox_tst_bhs_chunks = zox_tst_bhs_chunks_max;
    zox_tst_bhs_rounds = 2;
}

void zox_tsts_block_health_stress(ecs* world) {
    (void) world;
#ifndef zox_module_universe
    zox_tst_add("perf_block_health", zox_tst_bhs_ready, zox_tst_bhs_check, 120);
    zox_tst_set_setup("perf_block_health", NULL, 1);
    zox_tst_set_app("perf_block_health");
    zox_tst_set_perf("perf_block_health");
    zox_tst_add("block_health_stress", zox_tst_bhs_ready, zox_tst_bhs_check, 300);
    zox_tst_set_setup("block_health_stress", zox_tst_bhs_stress_setup, 1);
    zox_tst_set_app("block_health_stress");
    zox_tst_set_stress("block_health_stress");
#endif
}
