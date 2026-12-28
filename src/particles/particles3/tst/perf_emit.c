// tst: perf_particle_emit, what emitting costs a frame (perf, never asserted)
//  - 1 to 10000 particles a frame, from 1 emitter and from 100, each a child of its own parent as on characters (a table each)
//  - a particle lives 5 fixed frames, so as many die as are made: a frame has the making, the moving and the deleting
//  - the emit system's own time, every merge's and the whole frame's: the median of 40 frames, 3 rounds of every case in turns
//  - run: bash bsh/tests/perf.sh perf_particle_emit --module particles --release
#define zox_tst_perf_emit_warm 12
#define zox_tst_perf_emit_frames 40
#define zox_tst_perf_emit_rounds 3
#define zox_tst_perf_emit_life 5
#define zox_tst_perf_emit_cases 10
enum { zox_tst_perf_emit_system, zox_tst_perf_emit_merge, zox_tst_perf_emit_frame, zox_tst_perf_emit_parts };
static const int zox_tst_perf_emit_counts[] = { 1, 10, 100, 1000, 10000 };
static double zox_tst_perf_emit_times[zox_tst_perf_emit_cases][zox_tst_perf_emit_parts][zox_tst_perf_emit_rounds * zox_tst_perf_emit_frames];
static int zox_tst_perf_emit_alive[zox_tst_perf_emit_cases];

static inline int zox_tst_perf_emit_count(int test) {
    return zox_tst_perf_emit_counts[test % 5];
}

static inline int zox_tst_perf_emit_emitters(int test) {
    return test < 5 ? 1 : 100;
}

static byte zox_tst_perf_emit_ready(ecs* world) {
    static entity prefab, emitters[100], parents[100];
    static int test, round, frame, prefabs, span;
    static ulong last_spent;
    static ZoxWorldTimes last;
    if (!prefab) {
        if (!zox_tst_particle_prefabs_ready(world)) {
            return 0;
        }
        zox_tst_step(1.0 / 60);
        zox_measure_system_times(world);
        prefab = spawn_prefab_particle3(world);
        zox_setv(prefab, DestroyInTime, (zox_tst_perf_emit_life - 0.5) / 60);
        prefabs = zox_count_types(Particle3D);
        span = zox_system_index(zox_id(particle3d_emit_system));
    }
    const int count = zox_tst_perf_emit_count(test), length = zox_tst_perf_emit_emitters(test);
    const ZoxWorldTimes now = zox_world_times(world);
    const ulong spent = zox_system_spans[span].own[0];
    const int sample = frame - zox_tst_perf_emit_warm - 1;
    if (sample >= 0) {
        const int i = round * zox_tst_perf_emit_frames + sample;
        zox_tst_perf_emit_times[test][zox_tst_perf_emit_system][i] = (spent - last_spent) / 1000.0;
        zox_tst_perf_emit_times[test][zox_tst_perf_emit_merge][i] = (now.merge - last.merge) * 1000;
        zox_tst_perf_emit_times[test][zox_tst_perf_emit_frame][i] = (now.frame - last.frame) * 1000;
    }
    last = now;
    last_spent = spent;
    if (!frame) {
        for (int i = 0; i < length; i++) {
            const float3 at = { 500 + i * 4, 500, 500 };
            const int rate = count / length + (i < count % length);
            parents[i] = zox_new();
            zox_setv(parents[i], Position3D, at);
            emitters[i] = spawn_particle3D_emitter(world, parents[i], rate, float3_one, color_white);
            zox_link(world, emitters[i], ParticlePrefabLink, prefab);
        }
    }
    if (++frame <= zox_tst_perf_emit_warm + zox_tst_perf_emit_frames) {
        return 0;
    }
    zox_tst_perf_emit_alive[test] = zox_count_types(Particle3D) - prefabs;
    for (int i = 0; i < length; i++) {
        zox_delete(parents[i]);     // its emitter with it
    }
    frame = 0;
    if (++test == zox_tst_perf_emit_cases) {
        test = 0;
        round++;
    }
    zox_tst_progress(round * zox_tst_perf_emit_cases + test);
    return round == zox_tst_perf_emit_rounds;
}

static int zox_tst_perf_emit_compare(const void* a, const void* b) {
    const double x = *(const double*) a, y = *(const double*) b;
    return x < y ? -1 : x > y;
}

static void zox_tst_perf_emit_check(ecs* world) {
    (void) world;
    static const char* const parts[] = { "system", "merge", "frame" };
    const int samples = zox_tst_perf_emit_rounds * zox_tst_perf_emit_frames;
    for (int test = 0; test < zox_tst_perf_emit_cases; test++) {
        const int count = zox_tst_perf_emit_count(test), alive = zox_tst_perf_emit_alive[test];
        for (int part = 0; part < zox_tst_perf_emit_parts; part++) {
            double* times = zox_tst_perf_emit_times[test][part];
            qsort(times, samples, sizeof(double), zox_tst_perf_emit_compare);
            char what[64];
            snprintf(what, sizeof(what), "%s_%i_from_%i", parts[part], count, zox_tst_perf_emit_emitters(test));
            zox_tst_perf(what, times[samples / 2], "ms");
        }
        // the ones made this frame are counted too if they're made at its end
        zox_tst_check(alive == count * zox_tst_perf_emit_life || alive == count * (zox_tst_perf_emit_life - 1),
            "[%i] a frame from [%i] had [%i] alive", count, zox_tst_perf_emit_emitters(test), alive);
    }
}
