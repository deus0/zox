// tst: flecs_change_ways, the ways of writing a value an entity already has, and what an observer on it adds
//  - n entities with a particle's components (position, velocity, life, colour, 2 tags), each pass writes every one's life
//  - in place through a query's field, by ecs_get_mut one at a time, by ecs_set_id one at a time immediately, by ecs_set_id one
//      at a time deferred (as a system's sets are, the merge counted), and the two sets again with an observer on OnSet of life
//      listening (it counts what it hears)
//  - passes repeated so a run writes about 10 times [zox_tst_ways_total] values; the time is a write's, in ns
//  - each way in a world of its own, a warm up then rounds interleaved, the median logged; no speed is asserted
//  - checks every entity ended with the last pass's value, and the observer heard every set (and a way without one heard none)
//  - run: bash bsh/tst.sh flecs_change_ways, numbers: bash bsh/tests/perf.sh flecs_change_ways --release
#define zox_tst_chg_ways 6
#define zox_tst_chg_passes_factor 10
enum { zox_tst_chg_field, zox_tst_chg_get_mut, zox_tst_chg_set, zox_tst_chg_set_deferred, zox_tst_chg_set_observed,
    zox_tst_chg_set_deferred_observed };
const char* zox_tst_chg_names[zox_tst_chg_ways] = { "field", "get mut", "set", "set deferred", "set observed",
    "set deferred observed" };
int zox_tst_chg_wrong = 0;
static ecs_entity_t zox_tst_chg_entities[zox_tst_ways_max];
static long zox_tst_chg_heard;

static void zox_tst_chg_hear(ecs_iter_t* it) {
    zox_tst_chg_heard += it->count;
}

static inline int zox_tst_chg_is_observed(int way) {
    return way == zox_tst_chg_set_observed || way == zox_tst_chg_set_deferred_observed;
}

static inline int zox_tst_chg_is_deferred(int way) {
    return way == zox_tst_chg_set_deferred || way == zox_tst_chg_set_deferred_observed;
}

// one run: passes over n entities, ns a write
static double zox_tst_chg_run(int way, int n) {
    ZoxTstWays f = zox_tst_ways_world();
    ecs_world_t* w = f.w;
    ecs_bulk_desc_t desc = { .count = n };
    desc.ids[0] = f.tag_a;
    desc.ids[1] = f.tag_b;
    desc.ids[2] = f.position;
    desc.ids[3] = f.velocity;
    desc.ids[4] = f.life;
    desc.ids[5] = f.colour;
    memcpy(zox_tst_chg_entities, ecs_bulk_init(w, &desc), n * sizeof(ecs_entity_t));
    if (zox_tst_chg_is_observed(way)) {
        ecs_observer_desc_t observer = { 0 };
        observer.query.terms[0].id = f.life;
        observer.events[0] = EcsOnSet;
        observer.callback = zox_tst_chg_hear;
        ecs_observer_init(w, &observer);
    }
    ecs_query_t* query = NULL;
    if (way == zox_tst_chg_field) {
        ecs_query_desc_t q = { 0 };
        q.terms[0].id = f.life;
        query = ecs_query_init(w, &q);
    }
    zox_tst_chg_heard = 0;
    const int passes = zox_tst_ways_reps(n) * zox_tst_chg_passes_factor;
    const double start = zox_observer_now_ms();
    for (int p = 1; p <= passes; p++) {
        const float value = (float) p;
        if (way == zox_tst_chg_field) {
            ecs_iter_t it = ecs_query_iter(w, query);
            while (ecs_query_next(&it)) {
                float* lives = ecs_field_w_size(&it, sizeof(float), 0);
                for (int i = 0; i < it.count; i++) {
                    lives[i] = value;
                }
            }
        } else if (way == zox_tst_chg_get_mut) {
            for (int j = 0; j < n; j++) {
                *(float*) ecs_get_mut_id(w, zox_tst_chg_entities[j], f.life) = value;
            }
        } else {
            if (zox_tst_chg_is_deferred(way)) {
                zox_tst_ways_defer_begin(&f);
            }
            for (int j = 0; j < n; j++) {
                ecs_set_id(f.s, zox_tst_chg_entities[j], f.life, sizeof(float), &value);
            }
            if (zox_tst_chg_is_deferred(way)) {
                zox_tst_ways_defer_end(&f);
            }
        }
    }
    const double ms = zox_observer_now_ms() - start;
    int wrong = 0;
    for (int j = 0; j < n; j++) {
        wrong += *(const float*) ecs_get_id(w, zox_tst_chg_entities[j], f.life) != (float) passes;
    }
    const long expected_heard = zox_tst_chg_is_observed(way) ? (long) passes * n : 0;
    wrong += zox_tst_chg_heard != expected_heard;
    if (wrong) {
        zox_logw("[tst] flecs_change_ways %s n [%i]: [%i] wrong, heard [%li] of [%li]", zox_tst_chg_names[way], n, wrong,
            zox_tst_chg_heard, expected_heard);
    }
    zox_tst_chg_wrong += wrong != 0;
    if (query) {
        ecs_query_fini(query);
    }
    ecs_fini(w);
    return ms * 1000000.0 / ((double) passes * n);
}

byte zox_tst_change_ways_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_change_ways_go(const int* sizes, int count) {
    zox_log("[tst] [metric] flecs_change_ways ns a value written, median of [%i] rounds:", zox_tst_ways_rounds);
    for (int s = 0; s < count; s++) {
        const int n = sizes[s];
        double ns[zox_tst_chg_ways][zox_tst_ways_rounds];
        for (int round = -1; round < zox_tst_ways_rounds; round++) {     // -1 warms up
            for (int way = 0; way < zox_tst_chg_ways; way++) {
                const double v = zox_tst_chg_run(way, n);
                if (round >= 0) {
                    ns[way][round] = v;
                }
            }
        }
        char line[512];
        int length = 0;
        for (int way = 0; way < zox_tst_chg_ways; way++) {
            const double median = zox_tst_ways_median(ns[way], zox_tst_ways_rounds);
            length += snprintf(line + length, sizeof(line) - length, "%s [%.0f], ", zox_tst_chg_names[way], median);
            char what[96];
            snprintf(what, sizeof(what), "change %s %i", zox_tst_chg_names[way], n);
            zox_tst_ways_perf_name(what);
            zox_tst_perf(what, median, "ns");
        }
        zox_log("[tst] [metric] flecs_change_ways n [%i]: %s", n, line);
    }
    zox_tst_check(!zox_tst_chg_wrong, "[%i] runs wrote or heard wrong", zox_tst_chg_wrong);
}

void zox_tst_change_ways_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_perf_total;
    zox_tst_change_ways_go(zox_tst_ways_perf_sizes, sizeof(zox_tst_ways_perf_sizes) / sizeof(int));
}

// the same at 10000 and 50000 entities: out of the suites, run by hand
void zox_tst_change_ways_stress_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_stress_total;
    zox_tst_change_ways_go(zox_tst_ways_stress_sizes, sizeof(zox_tst_ways_stress_sizes) / sizeof(int));
}
