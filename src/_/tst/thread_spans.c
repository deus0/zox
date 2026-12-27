// tst: thread_spans, each thread's time in systems, what the perf tests' thread numbers are made of (profile/mcr/spans.c)
//  - a world of its own with 4 workers: a multi threaded system has an entity a thread, so every thread's time and all of it
//    split; a main thread system is the main thread's alone and not split; one it runs inside itself is counted once
//  - each takes a known time by the spans' own clock, so its thread has at least that
//  - run: bash bsh/tst.sh thread_spans
#define zox_tst_ts_threads 4
#define zox_tst_ts_us 200       // a system's, by zox_span_now

static entity zox_tst_ts_inner, zox_tst_ts_outer;

static void zox_tst_ts_work_system(iter* it) {
    zox_sys_on_begin();
    const ulong begin = zox_span_now();
    while (zox_span_now() - begin < zox_tst_ts_us) { }
    zox_sys_on_end();
}

static void zox_tst_ts_outer_system(iter* it) {
    zox_sys_on_begin();
    zox_run(it->world, zox_tst_ts_inner);
    zox_sys_on_end();
}

static entity zox_tst_ts_system(ecs* world, ecs_iter_action_t callback, entity component, entity phase, byte split) {
    ecs_system_desc_t desc = { .callback = callback, .phase = phase, .multi_threaded = split };
    desc.query.terms[0].id = component;
    return ecs_system_init(world, &desc);
}

static void zox_tst_thread_spans_check(ecs* zox_world) {
    (void) zox_world;
    ecs* world = ecs_init();
    ecs_set_threads(world, zox_tst_ts_threads);
    const entity component = ecs_new(world);
    for (int i = 0; i < zox_tst_ts_threads; i++) {
        ecs_add_id(world, ecs_new(world), component);
    }
    double busy[zox_threads_max], split[zox_threads_max];
    const double least = zox_tst_ts_us / 1000.0;
    zox_thread_spans_take(world, busy, split);
    const entity shared = zox_tst_ts_system(world, zox_tst_ts_work_system, component, EcsOnUpdate, 1);
    ecs_progress(world, 0);
    const int threads = zox_thread_spans_take(world, busy, split);
    zox_tst_check(threads == zox_tst_ts_threads, "[%i] threads, not [%i]", threads, zox_tst_ts_threads);
    for (int i = 0; i < threads; i++) {
        zox_tst_check(busy[i] >= least && split[i] == busy[i], "a shared system: thread [%i] busy [%.3fms], [%.3fms] of it split",
            i, busy[i], split[i]);
    }
    ecs_enable(world, shared, 0);
    // the main thread's own, run inside another
    zox_tst_ts_inner = zox_tst_ts_system(world, zox_tst_ts_work_system, component, 0, 0);
    zox_tst_ts_outer = zox_tst_ts_system(world, zox_tst_ts_outer_system, component, EcsOnUpdate, 0);
    // their own time is told apart by their spans, as systems of the engine's have them
    const int spans = zox_systems_count;
    zox_system_on_new(world, zox_tst_ts_inner);
    zox_system_on_new(world, zox_tst_ts_outer);
    const ulong begin = zox_span_now();
    ecs_progress(world, 0);
    const double wall = (zox_span_now() - begin) / 1000.0;
    zox_thread_spans_take(world, busy, split);
    zox_tst_check(busy[0] >= least && busy[0] <= wall && split[0] == 0, "a main thread system in another: [%.3fms] busy in "
        "[%.3fms], [%.3fms] split", busy[0], wall, split[0]);
    const double inner = zox_system_spans[spans].own[0] / 1000.0, outer = zox_system_spans[spans + 1].own[0] / 1000.0;
    zox_tst_check(inner >= least && inner + outer <= busy[0] + 0.0015, "of [%.3fms], the inner one's own [%.3fms], the outer's [%.3fms]",
        busy[0], inner, outer);
    zox_systems_count = spans;
    memset(&zox_system_spans[spans], 0, sizeof(zox_system_span) * 2);
    for (int i = 1; i < threads; i++) {
        zox_tst_check(busy[i] == 0, "a main thread system: thread [%i] busy [%.3fms]", i, busy[i]);
    }
    zox_thread_spans_take(world, busy, split);
    zox_tst_check(busy[0] == 0, "taken twice: [%.3fms]", busy[0]);
    ecs_fini(world);
}
