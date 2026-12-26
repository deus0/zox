// tst: perf_loose, what the loose bodies cost a frame (physics3/loose3)
//  - microseconds a frame of the whole system: 128 bodies standing with no loose box in the world; 64 boxes lying still among
//    them; 64 boxes each pushed by a body
//  - run: bash bsh/tst.sh perf_loose --release
// tst: perf_crowd, what those that stand cost each other a frame (loose3/fun/crowd.c)
//  - 100 and 300 of them: spread out 3 metres apart, a crowd all walking to its middle, and in a line, a step apart
//  - run: bash bsh/tst.sh perf_crowd --release
#define zox_tst_perf_loose_boxes 64
#define zox_tst_perf_loose_frames 60
static entity zox_tst_perf_loose[zox_tst_perf_loose_boxes], zox_tst_perf_loose_bodies[zox_tst_perf_loose_boxes * 2];

static byte zox_tst_perf_loose_ready(ecs* world) {
    for (int i = 0; i < zox_tst_perf_loose_boxes * 2; i++) {
        zox_tst_perf_loose_bodies[i] = zox_tst_loose_stander(world, (float3) { i % 16 * 3.0f, 0.5f, i / 16 * 3.0f }, 60);
    }
    return 1;
}

static void zox_tst_perf_loose_time(ecs* world, const char* name, int boxes, byte pushed) {
    zox_tst_bench bench = { 0 };
    for (int f = 0; f < zox_tst_perf_loose_frames; f++) {
        for (int i = 0; i < boxes && pushed; i++) {
            zox_tst_loose_walk(world, zox_tst_perf_loose_bodies[i], (float3) { 0, 0, 1 }, 1.0f / 60);
        }
        zox_delta_time = 1.0 / 60;
        const double begin = get_time_ms();
        zox_run(world, zox_id(loose3_system));
        zox_tst_bench_add(&bench, get_time_ms() - begin, 1);
        zox_tst_loose_run(world, zox_tst_perf_loose, boxes, 1, 1.0 / 60);
    }
    char unit[96];
    snprintf(unit, sizeof(unit), "ns a frame, slowest [%.0f]", bench.slowest);
    zox_tst_perf(name, zox_tst_bench_average(&bench), unit);
}

static void zox_tst_perf_loose_check(ecs* world) {
    zox_tst_perf_loose_time(world, "loose_none", 0, 0);
    for (int i = 0; i < zox_tst_perf_loose_boxes; i++) {
        zox_tst_perf_loose[i] = zox_tst_loose_box(world, (float3) { i % 16 * 3.0f, 0.3f, i / 16 * 3.0f + 0.8f }, float3_single(0.3f), 40);
    }
    zox_tst_perf_loose_time(world, "loose_still", zox_tst_perf_loose_boxes, 0);
    zox_tst_perf_loose_time(world, "loose_pushed", zox_tst_perf_loose_boxes, 1);
    zox_tst_check(zox_getv(zox_tst_perf_loose[0], Position3D).z > 0.85f, "they weren't pushed");
}

static void zox_tst_perf_crowd_time(ecs* world, const char* what, int count, float apart, int wide, float speed) {
    entity* e = zox_malloc(count * sizeof(entity));
    const float3 middle = { (wide - 1) * apart * 0.5f, 0.5f, (wide - 1) * apart * 0.5f };
    for (int i = 0; i < count; i++) {
        e[i] = zox_tst_loose_stander(world, (float3) { i % wide * apart, 0.5f, i / wide * apart }, 50 + i % 7 * 5);
    }
    zox_tst_bench bench = { 0 };
    for (int f = 0; f < zox_tst_perf_loose_frames * 2; f++) {
        for (int i = 0; i < count; i++) {
            const float3 to = float3_sub(middle, zox_getv(e[i], Position3D));
            zox_tst_loose_walk(world, e[i], speed ? float3_scale(float3_normalize(to), speed) : float3_zero, 1.0f / 60);
        }
        zox_delta_time = 1.0 / 60;
        const double begin = get_time_ms();
        zox_run(world, zox_id(loose3_system));
        const double end = get_time_ms();
        zox_run(world, zox_id(friction3_system));
        if (f >= zox_tst_perf_loose_frames) {   // settled in
            zox_tst_bench_add(&bench, end - begin, 1);
        }
    }
    char name[32], unit[96];
    snprintf(name, sizeof(name), "%s_%i", what, count);
    snprintf(unit, sizeof(unit), "ns a frame, slowest [%.0f]", bench.slowest);
    zox_tst_perf(name, zox_tst_bench_average(&bench), unit);
    for (int i = 0; i < count; i++) {
        zox_delete(e[i]);
    }
    zox_free(e);
}

static void zox_tst_perf_crowd_check(ecs* world) {
    const int counts[2] = { 100, 300 };
    for (byte i = 0; i < 2; i++) {
        const int wide = (int) ceilf(sqrtf(counts[i]));
        zox_tst_perf_crowd_time(world, "spread", counts[i], 3, wide, 0);
        zox_tst_perf_crowd_time(world, "crowd", counts[i], 0.6f, wide, 1.3f);
        zox_tst_perf_crowd_time(world, "line", counts[i], 1, 1, 0);
    }
}

static void zox_tsts_perf_loose(void) {
    zox_tst_add("perf_crowd", zox_tst_crowd_now, zox_tst_perf_crowd_check, 10);
    zox_tst_set_setup("perf_crowd", NULL, 1);
    zox_tst_set_perf("perf_crowd");
    zox_tst_add("perf_loose", zox_tst_perf_loose_ready, zox_tst_perf_loose_check, 10);
    zox_tst_set_setup("perf_loose", NULL, 1);
    zox_tst_set_perf("perf_loose");
}
