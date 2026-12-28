// tst: flecs_thread_ways, when one system's work is big enough to gain from workers, and what a merge costs
//  - work: a system on n entities in one table (flecs hands its rows to the workers), light work a row (one add) or
//      heavier (a short loop of floating point), on 1, 4 and every thread the machine has; the time is a frame's, in us
//  - merge: ecs_readonly_end (a barrier) with nothing queued and with 1000 commands queued by the stage, on 1 thread and
//      on all; the time is the merge's, in us
//  - each way in a world of its own, a warm up then rounds interleaved, the median logged; no speed is asserted
//  - checks every row was worked on exactly once a frame, and every queued command was applied
//  - run: bash bsh/tst.sh flecs_thread_ways, numbers: bash bsh/tests/perf.sh flecs_thread_ways --release
#define zox_tst_thw_threads 3
#define zox_tst_thw_works 2
#define zox_tst_thw_merges 4
#define zox_tst_thw_commands 1000
const char* zox_tst_thw_work_names[zox_tst_thw_works] = { "light", "heavy" };
int zox_tst_thw_wrong = 0;
static int zox_tst_thw_heavy_loops = 100;
static ecs_entity_t zox_tst_thw_entities[zox_tst_ways_max];

static int zox_tst_thw_all(void) {
    const long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    return cpus > 4 ? (int) cpus : 8;
}

// threads 1 is the main thread alone (no workers), the others a worker set of that size
static int zox_tst_thw_count(int index) {
    return index == 0 ? 1 : index == 1 ? 4 : zox_tst_thw_all();
}

static void zox_tst_thw_light(ecs_iter_t* it) {
    float* lives = ecs_field_w_size(it, sizeof(float), 0);
    for (int i = 0; i < it->count; i++) {
        lives[i] += 1;
    }
}

static void zox_tst_thw_heavy(ecs_iter_t* it) {
    float* lives = ecs_field_w_size(it, sizeof(float), 0);
    for (int i = 0; i < it->count; i++) {
        float x = lives[i];
        for (int l = 0; l < zox_tst_thw_heavy_loops; l++) {
            x = x * 1.0001f + 0.0001f;
        }
        lives[i] += 1.0f + (x - x);     // 1 more, as the light one: x - x keeps the loop from being dropped
    }
}

// work: frames of a system over n rows; us a frame
static double zox_tst_thw_work_run(int threads_index, int work, int n) {
    ZoxTstWays f = zox_tst_ways_world();
    ecs_world_t* w = f.w;
    static float zero_lives[zox_tst_ways_max];
    void* data[] = { zero_lives };
    ecs_bulk_desc_t desc = { .count = n, .data = data };
    desc.ids[0] = f.life;
    ecs_bulk_init(w, &desc);
    const int threads = zox_tst_thw_count(threads_index);
    if (threads > 1) {
        ecs_set_threads(w, threads);
    }
    ecs_system_desc_t system = { 0 };
    system.entity = ecs_new(w);
    ecs_add_pair(w, system.entity, EcsDependsOn, EcsOnUpdate);
    system.query.terms[0].id = f.life;
    system.callback = work ? zox_tst_thw_heavy : zox_tst_thw_light;
    system.multi_threaded = threads > 1;
    ecs_system_init(w, &system);
    const int frames = work ? 20 : 200;
    for (int p = 0; p < 3; p++) {
        ecs_progress(w, 0);
    }
    const double start = zox_observer_now_ms();
    for (int p = 0; p < frames; p++) {
        ecs_progress(w, 0);
    }
    const double us = (zox_observer_now_ms() - start) * 1000.0 / frames;
    // every row was worked on once a frame: all lives are the same, and as many as the frames run
    int wrong = 0;
    ecs_query_desc_t q = { 0 };
    q.terms[0].id = f.life;
    ecs_query_t* query = ecs_query_init(w, &q);
    ecs_iter_t it = ecs_query_iter(w, query);
    while (ecs_query_next(&it)) {
        const float* lives = ecs_field_w_size(&it, sizeof(float), 0);
        for (int i = 0; i < it.count; i++) {
            wrong += lives[i] != (float) (frames + 3);
        }
    }
    ecs_query_fini(query);
    if (wrong) {
        zox_logw("[tst] flecs_thread_ways %s on [%i] threads n [%i]: [%i] rows worked the wrong number of times",
            zox_tst_thw_work_names[work], threads, n, wrong);
    }
    zox_tst_thw_wrong += wrong != 0;
    ecs_fini(w);
    return us;
}

// merge: ways 0 and 1 nothing queued, on 1 thread and on all; 2 and 3 commands queued, on 1 thread and all; us a merge
static double zox_tst_thw_merge_run(int way) {
    ZoxTstWays f = zox_tst_ways_world();
    ecs_world_t* w = f.w;
    const int commands = way >= 2 ? zox_tst_thw_commands : 0;
    static float zero_lives[zox_tst_ways_max];
    void* data[] = { zero_lives };
    ecs_bulk_desc_t desc = { .count = zox_tst_thw_commands, .data = data };
    desc.ids[0] = f.life;
    memcpy(zox_tst_thw_entities, ecs_bulk_init(w, &desc), zox_tst_thw_commands * sizeof(ecs_entity_t));
    const int threads = way % 2 ? zox_tst_thw_all() : 1;
    if (threads > 1) {
        ecs_set_threads(w, threads);
    }
    const int merges = 200;
    double ms = 0;
    for (int m = 0; m < merges; m++) {
        ecs_readonly_begin(w, false);
        ecs_world_t* stage = ecs_get_stage(w, 0);
        const float value = (float) (m + 1);
        for (int j = 0; j < commands; j++) {
            ecs_set_id(stage, zox_tst_thw_entities[j], f.life, sizeof(float), &value);
        }
        const double start = zox_observer_now_ms();
        ecs_readonly_end(w);
        ms += zox_observer_now_ms() - start;
    }
    int wrong = 0;
    for (int j = 0; j < commands; j++) {
        wrong += *(const float*) ecs_get_id(w, zox_tst_thw_entities[j], f.life) != (float) merges;
    }
    zox_tst_thw_wrong += wrong != 0;
    if (wrong) {
        zox_logw("[tst] flecs_thread_ways merge way [%i]: [%i] queued commands not applied", way, wrong);
    }
    ecs_fini(w);
    return ms * 1000.0 / merges;
}

byte zox_tst_thread_ways_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_thread_ways_go(const int* sizes, int count) {
    for (int s = 0; s < count; s++) {
        const int n = sizes[s];
        zox_log("[tst] [metric] flecs_thread_ways [%i] entities, us a frame, median of [%i] rounds (all threads is [%i]):", n,
            zox_tst_ways_rounds, zox_tst_thw_all());
        double us[zox_tst_thw_works][zox_tst_thw_threads][zox_tst_ways_rounds];
        for (int round = -1; round < zox_tst_ways_rounds; round++) {     // -1 warms up
            for (int work = 0; work < zox_tst_thw_works; work++) {
                for (int t = 0; t < zox_tst_thw_threads; t++) {
                    const double v = zox_tst_thw_work_run(t, work, n);
                    if (round >= 0) {
                        us[work][t][round] = v;
                    }
                }
            }
        }
        for (int work = 0; work < zox_tst_thw_works; work++) {
            char line[256];
            int length = 0;
            for (int t = 0; t < zox_tst_thw_threads; t++) {
                const double median = zox_tst_ways_median(us[work][t], zox_tst_ways_rounds);
                length += snprintf(line + length, sizeof(line) - length, "%i threads [%.2f], ", zox_tst_thw_count(t), median);
                char what[96];
                snprintf(what, sizeof(what), "work %s %i threads %i", zox_tst_thw_work_names[work], zox_tst_thw_count(t), n);
                zox_tst_ways_perf_name(what);
                zox_tst_perf(what, median, "us");
            }
            zox_log("[tst] [metric] flecs_thread_ways n [%i] %s work: %s", n, zox_tst_thw_work_names[work], line);
        }
    }
    double merge[zox_tst_thw_merges][zox_tst_ways_rounds];
    for (int round = -1; round < zox_tst_ways_rounds; round++) {
        for (int way = 0; way < zox_tst_thw_merges; way++) {
            const double v = zox_tst_thw_merge_run(way);
            if (round >= 0) {
                merge[way][round] = v;
            }
        }
    }
    const char* names[zox_tst_thw_merges] = { "merge empty 1 thread", "merge empty all threads", "merge 1000 commands 1 thread",
        "merge 1000 commands all threads" };
    for (int way = 0; way < zox_tst_thw_merges; way++) {
        const double median = zox_tst_ways_median(merge[way], zox_tst_ways_rounds);
        zox_log("[tst] [metric] flecs_thread_ways %s: [%.2fus]", names[way], median);
        char what[96];
        snprintf(what, sizeof(what), "%s", names[way]);
        zox_tst_ways_perf_name(what);
        zox_tst_perf(what, median, "us");
    }
    zox_tst_check(!zox_tst_thw_wrong, "[%i] runs worked or merged wrong", zox_tst_thw_wrong);
}

void zox_tst_thread_ways_check(ecs* world) {
    (void) world;
    static const int sizes[] = { 100, 1000 };
    zox_tst_thread_ways_go(sizes, 2);
}

// the same at 10000 and 50000 entities: out of the suites, run by hand
void zox_tst_thread_ways_stress_check(ecs* world) {
    (void) world;
    zox_tst_thread_ways_go(zox_tst_ways_stress_sizes, sizeof(zox_tst_ways_stress_sizes) / sizeof(int));
}
