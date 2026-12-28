// tst: flecs_query_ways, the ways of finding entities and reading from them, over the same entities
//  - n children, 10 to a parent (EcsParent, not fragmenting), each with a life and (Group, target) with n / 10 targets, so
//      the children sit in n / 10 tables of 10; each parent has a position
//  - a cached query and an uncached one on life; a cached one on life and (Group, *); a cached and an uncached one on life
//      and position(up ChildOf), the parent's position read in the term; a cached query on life that reads the parent's
//      position one at a time (ecs_get_parent then ecs_get_id), and again with the parent kept in a link component (the child's own)
//  - passes repeated so a run visits about 10 times [zox_tst_ways_total] children; the time is a child's, in ns
//  - each way in a world of its own, a warm up then rounds interleaved, the median logged; no speed is asserted
//  - checks every way summed the same: the lives for the first three, the parents' positions for the rest
//  - run: bash bsh/tst.sh flecs_query_ways, numbers: bash bsh/tests/perf.sh flecs_query_ways --release
#define zox_tst_qw_ways 7
#define zox_tst_qw_family 10
enum { zox_tst_qw_cached, zox_tst_qw_uncached, zox_tst_qw_pair, zox_tst_qw_up_cached, zox_tst_qw_up_uncached,
    zox_tst_qw_get_parent, zox_tst_qw_get_link };
const char* zox_tst_qw_names[zox_tst_qw_ways] = { "cached", "uncached", "pair", "up auto", "up uncached", "get parent",
    "get link" };
int zox_tst_qw_wrong = 0;

static inline int zox_tst_qw_reads_parent(int way) {
    return way >= zox_tst_qw_up_cached;
}

// one run: passes over the n children, ns a child
static double zox_tst_qw_run(int way, int n) {
    ZoxTstWays f = zox_tst_ways_world();
    ecs_world_t* w = f.w;
    const int parents = n / zox_tst_qw_family > 0 ? n / zox_tst_qw_family : 1;
    const ecs_entity_t group = ecs_new(w);
    const ecs_entity_t link = zox_tst_ways_component(w, sizeof(ecs_entity_t), 8);     // a link: the parent in a component
    ecs_entity_t* targets = ecs_os_malloc_n(ecs_entity_t, parents);
    ecs_entity_t* parent_list = ecs_os_malloc_n(ecs_entity_t, parents);
    for (int p = 0; p < parents; p++) {
        targets[p] = ecs_new(w);
        parent_list[p] = ecs_new(w);
        const ZoxTstWaysVec position = { p + 1, 0, 0 };
        ecs_set_id(w, parent_list[p], f.position, sizeof(ZoxTstWaysVec), &position);
    }
    double expected = 0;
    const float life = zox_tst_ways_life;
    for (int j = 0; j < n; j++) {
        const int p = j / zox_tst_qw_family % parents;
        const ecs_entity_t c = ecs_new(w);
        ecs_set_id(w, c, f.life, sizeof(float), &life);
        ecs_set(w, c, EcsParent, { parent_list[p] });
        ecs_add_pair(w, c, group, targets[p]);
        ecs_set_id(w, c, link, sizeof(ecs_entity_t), &parent_list[p]);
        expected += zox_tst_qw_reads_parent(way) ? p + 1 : zox_tst_ways_life;
    }
    ecs_query_desc_t desc = { 0 };
    desc.cache_kind = (way == zox_tst_qw_uncached || way == zox_tst_qw_up_uncached) ? EcsQueryCacheNone : EcsQueryCacheAuto;     // cached where its terms allow (an up term can't be forced)
    desc.terms[0].id = f.life;
    if (way == zox_tst_qw_get_link) {
        desc.terms[1].id = link;
    } else if (way == zox_tst_qw_pair) {
        desc.terms[1].id = ecs_pair(group, EcsWildcard);
    } else if (way == zox_tst_qw_up_cached || way == zox_tst_qw_up_uncached) {
        desc.terms[1].id = f.position;
        desc.terms[1].src.id = EcsUp;
        desc.terms[1].trav = EcsChildOf;
    }
    ecs_query_t* query = ecs_query_init(w, &desc);
    const int passes = zox_tst_ways_reps(n) * 10;
    double sum = 0;
    const double start = zox_observer_now_ms();
    for (int p = 0; p < passes; p++) {
        sum = 0;
        ecs_iter_t it = ecs_query_iter(w, query);
        while (ecs_query_next(&it)) {
            const float* lives = ecs_field_w_size(&it, sizeof(float), 0);
            if (way == zox_tst_qw_up_cached || way == zox_tst_qw_up_uncached) {
                const ZoxTstWaysVec* positions = ecs_field_w_size(&it, sizeof(ZoxTstWaysVec), 1);
                for (int i = 0; i < it.count; i++) {
                    sum += ecs_field_is_self(&it, 1) ? positions[i].x : positions[0].x;
                }
            } else if (way == zox_tst_qw_get_parent) {
                for (int i = 0; i < it.count; i++) {
                    const ecs_entity_t parent = ecs_get_parent(w, it.entities[i]);
                    sum += ((const ZoxTstWaysVec*) ecs_get_id(w, parent, f.position))->x;
                }
            } else if (way == zox_tst_qw_get_link) {
                const ecs_entity_t* parents_of = ecs_field_w_size(&it, sizeof(ecs_entity_t), 1);
                for (int i = 0; i < it.count; i++) {
                    sum += ((const ZoxTstWaysVec*) ecs_get_id(w, parents_of[i], f.position))->x;
                }
            } else {
                for (int i = 0; i < it.count; i++) {
                    sum += lives[i];
                }
            }
        }
    }
    const double ms = zox_observer_now_ms() - start;
    const int wrong = sum != expected;
    if (wrong) {
        zox_logw("[tst] flecs_query_ways %s n [%i]: summed [%.0f] of [%.0f]", zox_tst_qw_names[way], n, sum, expected);
    }
    zox_tst_qw_wrong += wrong;
    ecs_query_fini(query);
    ecs_os_free(targets);
    ecs_os_free(parent_list);
    ecs_fini(w);
    return ms * 1000000.0 / ((double) passes * n);
}

byte zox_tst_query_ways_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_query_ways_go(const int* sizes, int count) {
    zox_log("[tst] [metric] flecs_query_ways ns a child visited, median of [%i] rounds:", zox_tst_ways_rounds);
    for (int s = 0; s < count; s++) {
        const int n = sizes[s];
        double ns[zox_tst_qw_ways][zox_tst_ways_rounds];
        for (int round = -1; round < zox_tst_ways_rounds; round++) {     // -1 warms up
            for (int way = 0; way < zox_tst_qw_ways; way++) {
                const double v = zox_tst_qw_run(way, n);
                if (round >= 0) {
                    ns[way][round] = v;
                }
            }
        }
        char line[512];
        int length = 0;
        for (int way = 0; way < zox_tst_qw_ways; way++) {
            const double median = zox_tst_ways_median(ns[way], zox_tst_ways_rounds);
            length += snprintf(line + length, sizeof(line) - length, "%s [%.1f], ", zox_tst_qw_names[way], median);
            char what[96];
            snprintf(what, sizeof(what), "query %s %i", zox_tst_qw_names[way], n);
            zox_tst_ways_perf_name(what);
            zox_tst_perf(what, median, "ns");
        }
        zox_log("[tst] [metric] flecs_query_ways n [%i]: %s", n, line);
    }
    zox_tst_check(!zox_tst_qw_wrong, "[%i] runs summed other values than the rest", zox_tst_qw_wrong);
}

void zox_tst_query_ways_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_perf_total;
    zox_tst_query_ways_go(zox_tst_ways_perf_sizes + 2, 2);     // 100 and 1000
}

// the same at 10000 and 50000 children: out of the suites, run by hand
void zox_tst_query_ways_stress_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_stress_total;
    zox_tst_query_ways_go(zox_tst_ways_stress_sizes, sizeof(zox_tst_ways_stress_sizes) / sizeof(int));
}
