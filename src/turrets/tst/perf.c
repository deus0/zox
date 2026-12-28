// tst: perf_turrets, what 10, 100 and 500 turrets cost with foes moving about them (a perf test)
//  - in the air chunk fixture's 18 chunks (air_chunk.c), 4 bare foes in each going round its middle, passing in and out of
//    sight range. Turrets are added up to each count, then their systems are timed over 240 fixed frames
//  - logs each system's milliseconds a frame, average and slowest, all of them, and the world's merges (adding and removing
//    tags costs there, the rest of the world's with it). Those on workers add up every worker's
//  - run: bash bsh/tst.sh perf_turrets --release
#define zox_tst_pturret_counts 3
#define zox_tst_pturret_systems 16
#define zox_tst_pturret_frames 240
#define zox_tst_pturret_settle 60   // frames for their heads and first shots
#define zox_tst_pturret_chunks 18
#define zox_tst_pturret_foes 72
#define zox_tst_pturret_range 6     // blocks

typedef struct {
    entity system[zox_tst_pturret_systems];
    double total[zox_tst_pturret_systems];
    double slowest[zox_tst_pturret_systems];
    int count;
    double now;         // this frame's, all of them
    double all;
    double all_slowest;
    int targets;        // turrets with one, summed over the frames
    double merge_last;  // the world's merges, summed up to the last frame
    double merge;
    double merge_slowest;
} zox_tst_pturret_times;

static const int zox_tst_pturret_sizes[zox_tst_pturret_counts] = { 10, 100, 500 };
static zox_tst_pturret_times zox_tst_pturrets[zox_tst_pturret_counts];
static entity zox_tst_pturret_foe[zox_tst_pturret_foes];
static entity zox_tst_pturret_block;
static int zox_tst_pturret_index, zox_tst_pturret_frame, zox_tst_pturret_placed;

static entity zox_tst_pturret_chunk(entity air, int i) {
    const int c = i % zox_tst_pturret_chunks;
    return c ? zox_tst_air_neighbors[c - 1] : air;
}

static inline byte3 zox_tst_pturret_at(int i) {
    const int s = i / zox_tst_pturret_chunks;
    return (byte3) { (byte) (1 + (s % 7) * 2), 6, (byte) (1 + (s / 7) * 2) };
}

static void zox_tst_pturret_place(ecs* world, entity air, int count) {
    const byte value = zox_getv(zox_tst_pturret_block, BlockIndex);
    for (; zox_tst_pturret_placed < count; zox_tst_pturret_placed++) {
        const entity chunk = zox_tst_pturret_chunk(air, zox_tst_pturret_placed);
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value,
            .position = zox_tst_pturret_at(zox_tst_pturret_placed), .data = block_pointing(float3_down) });
    }
}

// a foe's place: round its chunk's middle, wider and faster by which it is
static void zox_tst_pturret_move(ecs* world, entity air, int frame) {
    for (int i = 0; i < zox_tst_pturret_foes; i++) {
        const float turn = i * 1.7f + frame * (0.01f + 0.003f * (i % 5)), wide = 2.0f + i % 5;
        zox_setv(zox_tst_pturret_foe[i], Position3D, zox_tst_air_position(world, zox_tst_pturret_chunk(air, i),
            (float3) { 7.5f + wide * cosf(turn), 9.0f, 7.5f + wide * sinf(turn) }));
    }
}

static void zox_tst_pturret_build(ecs* world, entity air) {
    zox_tst_pturret_block = zox_tst_turret_kind(world, zox_tst_world_realm, zox_tst_pturret_range);
    for (int i = 0; i < zox_tst_pturret_foes; i++) {
        const entity e = zox_new();
        zox_add(e, Monster);
        zox_setv(e, Position3D, float3_zero);
        zox_tst_pturret_foe[i] = e;
        add_to_ChunkEntities(zox_getm(zox_tst_pturret_chunk(air, i), ChunkEntities), e);
    }
    zox_tst_pturret_move(world, air, 0);
    zox_measure_system_times(world);
}

// how many of them stand, and how many of those have a target
static int zox_tst_pturret_standing(ecs* world, entity air, int* targets) {
    int standing = 0;
    for (int i = 0; i < zox_tst_pturret_placed; i++) {
        const entity e = zox_tst_turret_vode(world, zox_tst_pturret_chunk(air, i), zox_tst_pturret_at(i));
        if (zox_valid(e) && zox_has(e, Turret)) {
            standing++;
            *targets += zox_getv(e, Target) != 0;
        }
    }
    return standing;
}

static void zox_tst_pturret_time(ecs* world, entity system, double seconds, byte multi_threaded, void* ctx) {
    (void) multi_threaded;
    zox_tst_pturret_times* t = ctx;
    if (strncmp(zox_get_name(system), "turret_", 7)) {
        return;
    }
    int i = 0;
    while (i < t->count && t->system[i] != system) {
        i++;
    }
    if (i == zox_tst_pturret_systems) {
        return;
    }
    t->count = i == t->count ? i + 1 : t->count;
    t->system[i] = system;
    t->total[i] += seconds;
    t->slowest[i] = fmax(t->slowest[i], seconds);
    t->now += seconds;
}

static void zox_tst_pturret_merges(ecs* world, zox_tst_pturret_times* t) {
    const double merged = zox_world_times(world).merge, now = t->merge_last ? merged - t->merge_last : 0;
    t->merge_last = merged;
    t->merge += now;
    t->merge_slowest = fmax(t->merge_slowest, now);
}

static byte zox_tst_perf_turrets_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    const entity air = zox_tst_air_chunk(world);
    if (!air) {
        return 0;
    }
    if (!zox_tst_pturret_block) {
        zox_tst_pturret_build(world, air);
    }
    const int size = zox_tst_pturret_sizes[zox_tst_pturret_index];
    zox_tst_pturret_times* t = &zox_tst_pturrets[zox_tst_pturret_index];
    int targets = 0;
    zox_tst_pturret_place(world, air, size);
    zox_tst_waiting = "every turret placed";
    if (zox_tst_pturret_standing(world, air, &targets) < size) {
        return 0;
    }
    const int f = zox_tst_pturret_frame++;
    zox_tst_pturret_move(world, air, f);
    zox_tst_progress(zox_tst_pturret_index * 1000 + f);
    zox_tst_waiting = "their frames timed";
    if (f < zox_tst_pturret_settle) {
        return 0;
    }
    t->now = 0;
    zox_each_system_time(world, zox_tst_pturret_time, t);
    t->all += t->now;
    t->all_slowest = fmax(t->all_slowest, t->now);
    t->targets += targets;
    zox_tst_pturret_merges(world, t);
    if (f < zox_tst_pturret_settle + zox_tst_pturret_frames - 1) {
        return 0;
    }
    zox_tst_pturret_frame = 0;
    return ++zox_tst_pturret_index == zox_tst_pturret_counts;
}

static void zox_tst_pturret_log(int size, const char* name, double total, double slowest) {
    char what[96], unit[64];
    snprintf(what, sizeof(what), "%i_%s", size, name);
    snprintf(unit, sizeof(unit), "ms a frame, slowest [%.3f]", slowest * 1000);
    zox_tst_perf(what, total * 1000 / zox_tst_pturret_frames, unit);
}

static void zox_tst_perf_turrets_check(ecs* world) {
    zox_tst_check(zox_tst_pturret_index == zox_tst_pturret_counts, "it stopped at [%i] turrets",
        zox_tst_pturret_sizes[zox_tst_pturret_index % zox_tst_pturret_counts]);
    for (int i = 0; i < zox_tst_pturret_index; i++) {
        const zox_tst_pturret_times* t = &zox_tst_pturrets[i];
        const int size = zox_tst_pturret_sizes[i];
        zox_tst_check(t->targets > 0, "none of [%i] turrets had a target", size);
        zox_tst_pturret_log(size, "all", t->all, t->all_slowest);
        zox_tst_pturret_log(size, "merges", t->merge, t->merge_slowest);
        for (int j = 0; j < t->count; j++) {
            if (t->total[j] > 0) {
                zox_tst_pturret_log(size, zox_get_name(t->system[j]), t->total[j], t->slowest[j]);
            }
        }
        zox_log("[tst] [metric] perf_turrets: of [%i] turrets [%i] have a target, a frame", size, t->targets / zox_tst_pturret_frames);
    }
}
