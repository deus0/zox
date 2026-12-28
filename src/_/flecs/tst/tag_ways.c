// tst: flecs_tag_ways, a state as a tag (fragmenting), a non fragmenting tag, or a byte checked in the loop
//  - n entities with a position and a life, the first 1%, 10% or 100% of them "in the state"
//  - iterate: a system's query visits the entities in the state and adds to their life; the byte's query visits every
//      entity and checks the byte in the loop; the time is a pass's, in ns an entity in the state
//  - toggle: the state put on and taken off those entities again, deferred as a system's commands are (the merge counted),
//      a tag added and removed, a byte set to 1 and back to 0; the time is a toggle's (on and off), in ns an entity
//  - each way in a world of its own, a warm up then rounds interleaved, the median logged; no speed is asserted
//  - checks the work was done to the entities in the state and no other, and a toggle left the state where it began
//  - run: bash bsh/tst.sh flecs_tag_ways, numbers: bash bsh/tests/perf.sh flecs_tag_ways --release
#define zox_tst_tw_ways 3
#define zox_tst_tw_fractions 3
enum { zox_tst_tw_tag, zox_tst_tw_non_fragment, zox_tst_tw_byte };
const char* zox_tst_tw_names[zox_tst_tw_ways] = { "tag", "non fragmenting tag", "byte" };
const int zox_tst_tw_percents[zox_tst_tw_fractions] = { 1, 10, 100 };
int zox_tst_tw_wrong = 0;
static ecs_entity_t zox_tst_tw_entities[zox_tst_ways_max];

// n entities, the first k in the state: builds the world and the state's id (a tag, a non fragmenting one, a byte component)
static ZoxTstWays zox_tst_tw_world(int way, int n, int k, ecs_id_t* state) {
    ZoxTstWays f = zox_tst_ways_world();
    ecs_world_t* w = f.w;
    if (way == zox_tst_tw_byte) {
        *state = zox_tst_ways_component(w, 1, 1);
    } else {
        *state = ecs_new(w);
        if (way == zox_tst_tw_non_fragment) {
            ecs_add_id(w, *state, EcsDontFragment);
        }
    }
    // zeroed data: a bulk spawn without it leaves the memory as it was
    static ZoxTstWaysVec zero_positions[zox_tst_ways_max];
    static float zero_lives[zox_tst_ways_max];
    static byte zero_bytes[zox_tst_ways_max];
    void* data[] = { zero_positions, zero_lives, zero_bytes };
    ecs_bulk_desc_t desc = { .count = n, .data = data };
    desc.ids[0] = f.position;
    desc.ids[1] = f.life;
    if (way == zox_tst_tw_byte) {
        desc.ids[2] = *state;
    }
    memcpy(zox_tst_tw_entities, ecs_bulk_init(w, &desc), n * sizeof(ecs_entity_t));
    const byte on = 1;
    for (int j = 0; j < k; j++) {
        if (way == zox_tst_tw_byte) {
            ecs_set_id(w, zox_tst_tw_entities[j], *state, 1, &on);
        } else {
            ecs_add_id(w, zox_tst_tw_entities[j], *state);
        }
    }
    return f;
}

// how many entities are in the state now (the tag's query, or the bytes)
static long zox_tst_tw_in_state(ZoxTstWays* f, int way, ecs_id_t state) {
    long count = 0;
    ecs_query_desc_t desc = { 0 };
    desc.terms[0].id = f->life;
    desc.terms[1].id = state;
    ecs_query_t* query = ecs_query_init(f->w, &desc);
    ecs_iter_t it = ecs_query_iter(f->w, query);
    while (ecs_query_next(&it)) {
        if (way == zox_tst_tw_byte) {
            const byte* bytes = ecs_field_w_size(&it, 1, 1);
            for (int i = 0; i < it.count; i++) {
                count += bytes[i] != 0;
            }
        } else {
            count += it.count;
        }
    }
    ecs_query_fini(query);
    return count;
}

// iterate: passes over the entities, ns an entity in the state
static double zox_tst_tw_iterate(int way, int n, int k) {
    ecs_id_t state;
    ZoxTstWays f = zox_tst_tw_world(way, n, k, &state);
    ecs_world_t* w = f.w;
    ecs_query_desc_t desc = { 0 };
    desc.terms[0].id = f.life;
    desc.terms[1].id = state;
    ecs_query_t* query = ecs_query_init(w, &desc);
    const int passes = zox_tst_ways_reps(n) * 10;
    const double start = zox_observer_now_ms();
    for (int p = 0; p < passes; p++) {
        ecs_iter_t it = ecs_query_iter(w, query);
        while (ecs_query_next(&it)) {
            float* lives = ecs_field_w_size(&it, sizeof(float), 0);
            if (way == zox_tst_tw_byte) {
                const byte* bytes = ecs_field_w_size(&it, 1, 1);
                for (int i = 0; i < it.count; i++) {
                    if (bytes[i]) {
                        lives[i] += 1;
                    }
                }
            } else {
                for (int i = 0; i < it.count; i++) {
                    lives[i] += 1;
                }
            }
        }
    }
    const double ms = zox_observer_now_ms() - start;
    int wrong = 0;
    for (int j = 0; j < n; j++) {
        float value = 0;
        const float* life = ecs_get_id(w, zox_tst_tw_entities[j], f.life);
        value = life ? *life : -1;
        wrong += value != (j < k ? (float) passes : 0);
    }
    zox_tst_tw_wrong += wrong != 0;
    if (wrong) {
        zox_logw("[tst] flecs_tag_ways iterate %s n [%i] in state [%i]: [%i] lives wrong", zox_tst_tw_names[way], n, k, wrong);
    }
    ecs_query_fini(query);
    ecs_fini(w);
    return ms * 1000000.0 / ((double) passes * k);
}

// toggle: the state on and off for the first k, ns an entity
static double zox_tst_tw_toggle(int way, int n, int k) {
    ecs_id_t state;
    ZoxTstWays f = zox_tst_tw_world(way, n, 0, &state);
    const int passes = zox_tst_ways_reps(n) / 4 + 1;
    const byte on = 1, off = 0;
    const double start = zox_observer_now_ms();
    for (int p = 0; p < passes; p++) {
        zox_tst_ways_defer_begin(&f);
        for (int j = 0; j < k; j++) {
            if (way == zox_tst_tw_byte) {
                ecs_set_id(f.s, zox_tst_tw_entities[j], state, 1, &on);
            } else {
                ecs_add_id(f.s, zox_tst_tw_entities[j], state);
            }
        }
        zox_tst_ways_defer_end(&f);
        zox_tst_ways_defer_begin(&f);
        for (int j = 0; j < k; j++) {
            if (way == zox_tst_tw_byte) {
                ecs_set_id(f.s, zox_tst_tw_entities[j], state, 1, &off);
            } else {
                ecs_remove_id(f.s, zox_tst_tw_entities[j], state);
            }
        }
        zox_tst_ways_defer_end(&f);
    }
    const double ms = zox_observer_now_ms() - start;
    // it left none in the state, and puts on k when asked once more
    int wrong = zox_tst_tw_in_state(&f, way, state) != 0;
    zox_tst_ways_defer_begin(&f);
    for (int j = 0; j < k; j++) {
        if (way == zox_tst_tw_byte) {
            ecs_set_id(f.s, zox_tst_tw_entities[j], state, 1, &on);
        } else {
            ecs_add_id(f.s, zox_tst_tw_entities[j], state);
        }
    }
    zox_tst_ways_defer_end(&f);
    wrong += zox_tst_tw_in_state(&f, way, state) != k;
    zox_tst_tw_wrong += wrong != 0;
    if (wrong) {
        zox_logw("[tst] flecs_tag_ways toggle %s n [%i] in state [%i]: the state was wrong", zox_tst_tw_names[way], n, k);
    }
    ecs_fini(f.w);
    return ms * 1000000.0 / ((double) passes * k);
}

byte zox_tst_tag_ways_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_tag_ways_go(const int* sizes, int count) {
    for (int toggle = 0; toggle < 2; toggle++) {
        zox_log("[tst] [metric] flecs_tag_ways %s, ns an entity in the state, median of [%i] rounds:", toggle ? "toggle on and off" : "iterate",
            zox_tst_ways_rounds);
        for (int s = 0; s < count; s++) {
            const int n = sizes[s];
            for (int fraction = 0; fraction < zox_tst_tw_fractions; fraction++) {
                const int k = n * zox_tst_tw_percents[fraction] / 100 > 0 ? n * zox_tst_tw_percents[fraction] / 100 : 1;
                double ns[zox_tst_tw_ways][zox_tst_ways_rounds];
                for (int round = -1; round < zox_tst_ways_rounds; round++) {     // -1 warms up
                    for (int way = 0; way < zox_tst_tw_ways; way++) {
                        const double v = toggle ? zox_tst_tw_toggle(way, n, k) : zox_tst_tw_iterate(way, n, k);
                        if (round >= 0) {
                            ns[way][round] = v;
                        }
                    }
                }
                char line[256];
                int length = 0;
                for (int way = 0; way < zox_tst_tw_ways; way++) {
                    const double median = zox_tst_ways_median(ns[way], zox_tst_ways_rounds);
                    length += snprintf(line + length, sizeof(line) - length, "%s [%.0f], ", zox_tst_tw_names[way], median);
                    char what[96];
                    snprintf(what, sizeof(what), "%s %s %i of %i", toggle ? "toggle" : "iterate", zox_tst_tw_names[way], k, n);
                    zox_tst_ways_perf_name(what);
                    zox_tst_perf(what, median, "ns");
                }
                zox_log("[tst] [metric] flecs_tag_ways %s n [%i] in state [%i%%]: %s", toggle ? "toggle" : "iterate", n,
                    zox_tst_tw_percents[fraction], line);
            }
        }
    }
    zox_tst_check(!zox_tst_tw_wrong, "[%i] runs did the work wrong", zox_tst_tw_wrong);
}

void zox_tst_tag_ways_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_perf_total;
    zox_tst_tag_ways_go(zox_tst_ways_perf_sizes + 2, 2);     // 100 and 1000
}

// the same at 10000 and 50000 entities: out of the suites, run by hand
void zox_tst_tag_ways_stress_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_stress_total;
    zox_tst_tag_ways_go(zox_tst_ways_stress_sizes, sizeof(zox_tst_ways_stress_sizes) / sizeof(int));
}
