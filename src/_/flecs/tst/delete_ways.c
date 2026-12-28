// tst: flecs_delete_ways, the ways of deleting particle shaped entities (4 data components, 2 tags), and parents with children
//  - alone: one at a time immediately, one at a time deferred (as a system's deletes are, the merge counted), a query's
//      matches one at a time deferred, and everything with a tag in one call (ecs_delete_with: whole tables)
//  - parents with 3 children each: a fragmenting parent (ChildOf: each parent a table's worth of its own) and our non
//      fragmenting one (EcsParent), deleting the parents deferred, one at a time immediately, and with ecs_delete_with;
//      the children go by the parent's cleanup
//  - at 1, 10, 100 and 1000 entities (parents) a batch (flecs_delete_ways_stress: 10000 and 50000), batches repeated so a run deletes about 10000; the time
//      is an entity's (a parent's with its children), in ns; only the delete is timed, the build before it isn't
//  - each way in a world of its own, a warm up then rounds interleaved, the median logged; no speed is asserted
//  - checks everything was dead after, children too, and nothing else was touched
//  - run: bash bsh/tst.sh flecs_delete_ways, numbers: bash bsh/tests/perf.sh flecs_delete_ways --release
#define zox_tst_dw_ways 6
#define zox_tst_dw_children 3
// the ways of deleting entities alone
enum { zox_tst_dw_flat_immediate, zox_tst_dw_flat_deferred, zox_tst_dw_flat_query, zox_tst_dw_flat_with, zox_tst_dw_flat_ways };
// the ways of deleting parents with their children: a kind (ChildOf, or nf: our non fragmenting EcsParent) and how
enum { zox_tst_dw_childof_deferred, zox_tst_dw_nf_deferred, zox_tst_dw_childof_immediate, zox_tst_dw_nf_immediate,
    zox_tst_dw_childof_with, zox_tst_dw_nf_with };
const char* zox_tst_dw_flat_names[zox_tst_dw_flat_ways] = { "immediate", "deferred", "query deferred", "delete with" };
const char* zox_tst_dw_parent_names[zox_tst_dw_ways] = { "childof deferred", "nf deferred", "childof immediate",
    "nf immediate", "childof delete with", "nf delete with" };
int zox_tst_dw_wrong = 0;

static inline int zox_tst_dw_is_nf(int way) {
    return way == zox_tst_dw_nf_deferred || way == zox_tst_dw_nf_immediate || way == zox_tst_dw_nf_with;
}

static inline int zox_tst_dw_is_deferred(int way) {
    return way == zox_tst_dw_childof_deferred || way == zox_tst_dw_nf_deferred;
}

static inline int zox_tst_dw_is_with(int way) {
    return way == zox_tst_dw_childof_with || way == zox_tst_dw_nf_with;
}

static ecs_entity_t zox_tst_dw_parents[zox_tst_ways_max];
static ecs_entity_t zox_tst_dw_kids[zox_tst_ways_max * zox_tst_dw_children];
static ZoxTstWaysVec zox_tst_dw_positions[zox_tst_ways_max];
static float zox_tst_dw_lives[zox_tst_ways_max];
static ZoxTstWaysVec zox_tst_dw_velocities[zox_tst_ways_max];
static ZoxTstWaysColour zox_tst_dw_colours[zox_tst_ways_max];

// n parents in bulk, and [kids] children each (not in bulk: a parent's own table for ChildOf)
static void zox_tst_dw_build(ZoxTstWays* f, int n, int kids, int non_fragment) {
    for (int j = 0; j < n; j++) {
        zox_tst_dw_positions[j] = (ZoxTstWaysVec) { j + 1, 0, 0 };
        zox_tst_dw_lives[j] = zox_tst_ways_life;
        zox_tst_dw_velocities[j] = zox_tst_ways_velocity;
        zox_tst_dw_colours[j] = zox_tst_ways_colour;
    }
    void* data[] = { NULL, NULL, zox_tst_dw_positions, zox_tst_dw_velocities, zox_tst_dw_lives, zox_tst_dw_colours };
    ecs_bulk_desc_t desc = { .count = n, .data = data };
    desc.ids[0] = f->tag_a;
    desc.ids[1] = f->tag_b;
    desc.ids[2] = f->position;
    desc.ids[3] = f->velocity;
    desc.ids[4] = f->life;
    desc.ids[5] = f->colour;
    memcpy(zox_tst_dw_parents, ecs_bulk_init(f->w, &desc), n * sizeof(ecs_entity_t));
    for (int j = 0; j < n; j++) {
        for (int c = 0; c < kids; c++) {
            const ecs_entity_t e = ecs_new(f->w);
            ecs_set_id(f->w, e, f->position, sizeof(ZoxTstWaysVec), &zox_tst_dw_positions[j]);
            ecs_set_id(f->w, e, f->life, sizeof(float), &zox_tst_dw_lives[j]);
            if (non_fragment) {
                ecs_set(f->w, e, EcsParent, { zox_tst_dw_parents[j] });
            } else {
                ecs_add_pair(f->w, e, EcsChildOf, zox_tst_dw_parents[j]);
            }
            zox_tst_dw_kids[j * kids + c] = e;
        }
    }
}

// the children are of the kind asked for: all answer to (ChildOf, parent), and only the non fragmenting ones hold the EcsParent component
static int zox_tst_dw_wrong_kind(ZoxTstWays* f, int n, int kids, int non_fragment) {
    int wrong = 0;
    for (int j = 0; j < n; j++) {
        for (int c = 0; c < kids; c++) {
            const ecs_entity_t e = zox_tst_dw_kids[j * kids + c];
            const int childof = ecs_has_pair(f->w, e, EcsChildOf, zox_tst_dw_parents[j]);
            const int nf = ecs_has_id(f->w, e, ecs_id(EcsParent));
            wrong += !childof || nf != non_fragment;     // an EcsParent child answers to ChildOf too
            wrong += ecs_get_parent(f->w, e) != zox_tst_dw_parents[j];
        }
    }
    return wrong;
}

// what's in the world for a way to delete after a build: the entities (parents, with kids)
static void zox_tst_dw_delete(ZoxTstWays* f, int way, int n, int kids, ecs_query_t* query) {
    if (kids) {
        if (zox_tst_dw_is_with(way)) {
            ecs_delete_with(f->w, f->tag_a);
            return;
        }
        const int deferred = zox_tst_dw_is_deferred(way);
        if (deferred) {
            zox_tst_ways_defer_begin(f);
        }
        for (int j = 0; j < n; j++) {
            ecs_delete(f->s, zox_tst_dw_parents[j]);
        }
        if (deferred) {
            zox_tst_ways_defer_end(f);
        }
    } else if (way == zox_tst_dw_flat_immediate) {
        for (int j = 0; j < n; j++) {
            ecs_delete(f->s, zox_tst_dw_parents[j]);
        }
    } else if (way == zox_tst_dw_flat_deferred) {
        zox_tst_ways_defer_begin(f);
        for (int j = 0; j < n; j++) {
            ecs_delete(f->s, zox_tst_dw_parents[j]);
        }
        zox_tst_ways_defer_end(f);
    } else if (way == zox_tst_dw_flat_query) {
        zox_tst_ways_defer_begin(f);
        ecs_iter_t it = ecs_query_iter(f->w, query);
        while (ecs_query_next(&it)) {
            for (int i = 0; i < it.count; i++) {
                ecs_delete(f->s, it.entities[i]);
            }
        }
        zox_tst_ways_defer_end(f);
    } else {
        ecs_delete_with(f->w, f->tag_a);
    }
}

// one run: reps batches of n built (not timed) and deleted (timed); ns a parent. kids 0: the flat ways, else a parent way
static double zox_tst_dw_run(int way, int n, int kids) {
    ZoxTstWays f = zox_tst_ways_world();
    const int reps = kids ? (zox_tst_ways_reps(n) + 1) / 2 : zox_tst_ways_reps(n);     // children multiply the work
    const int non_fragment = kids && zox_tst_dw_is_nf(way);
    double ms = 0;
    int wrong = 0;
    ecs_query_t* query = NULL;
    if (!kids && way == zox_tst_dw_flat_query) {
        ecs_query_desc_t desc = { 0 };
        desc.terms[0].id = f.tag_a;
        query = ecs_query_init(f.w, &desc);
    }
    for (int r = 0; r < reps; r++) {
        zox_tst_dw_build(&f, n, kids, non_fragment);
        wrong += zox_tst_dw_wrong_kind(&f, n, kids, non_fragment);
        const double start = zox_observer_now_ms();
        zox_tst_dw_delete(&f, way, n, kids, query);
        ms += zox_observer_now_ms() - start;
        for (int j = 0; j < n; j++) {
            wrong += ecs_is_alive(f.w, zox_tst_dw_parents[j]);
            for (int c = 0; c < kids; c++) {
                wrong += ecs_is_alive(f.w, zox_tst_dw_kids[j * kids + c]);
            }
        }
        wrong += zox_tst_ways_sum(&f).count != 0;
    }
    if (wrong) {
        zox_logw("[tst] flecs_delete_ways %s n [%i] kids [%i]: [%i] wrong", kids ? zox_tst_dw_parent_names[way] : zox_tst_dw_flat_names[way],
            n, kids, wrong);
    }
    zox_tst_dw_wrong += wrong != 0;
    if (query) {
        ecs_query_fini(query);
    }
    ecs_fini(f.w);
    return ms * 1000000.0 / ((double) reps * n);
}

byte zox_tst_delete_ways_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_delete_ways_go(const int* sizes, int count) {
    for (int group = 0; group < 2; group++) {
        const int kids = group ? zox_tst_dw_children : 0;
        const int ways = group ? zox_tst_dw_ways : zox_tst_dw_flat_ways;
        const char** names = group ? zox_tst_dw_parent_names : zox_tst_dw_flat_names;
        zox_log("[tst] [metric] flecs_delete_ways %s, ns a %s, median of [%i] rounds:", group ? "parents with 3 children" : "alone",
            group ? "parent with its children" : "entity", zox_tst_ways_rounds);
        for (int s = 0; s < count; s++) {
            const int n = sizes[s];
            double ns[zox_tst_dw_ways][zox_tst_ways_rounds];
            for (int round = -1; round < zox_tst_ways_rounds; round++) {     // -1 warms up
                for (int way = 0; way < ways; way++) {
                    const double v = zox_tst_dw_run(way, n, kids);
                    if (round >= 0) {
                        ns[way][round] = v;
                    }
                }
            }
            char line[512];
            int length = 0;
            for (int way = 0; way < ways; way++) {
                const double median = zox_tst_ways_median(ns[way], zox_tst_ways_rounds);
                length += snprintf(line + length, sizeof(line) - length, "%s [%.0f], ", names[way], median);
                char what[96];
                snprintf(what, sizeof(what), "delete%s %s %i", group ? " parent" : "", names[way], n);
                zox_tst_ways_perf_name(what);
                zox_tst_perf(what, median, "ns");
            }
            zox_log("[tst] [metric] flecs_delete_ways n [%i]: %s", n, line);
        }
    }
    zox_tst_check(!zox_tst_dw_wrong, "[%i] runs left something alive", zox_tst_dw_wrong);
}

void zox_tst_delete_ways_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_perf_total;
    zox_tst_delete_ways_go(zox_tst_ways_perf_sizes, sizeof(zox_tst_ways_perf_sizes) / sizeof(int));
}

// the same at 10000 and 50000 a batch: out of the suites, run by hand
void zox_tst_delete_ways_stress_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_stress_total;
    zox_tst_delete_ways_go(zox_tst_ways_stress_sizes, sizeof(zox_tst_ways_stress_sizes) / sizeof(int));
}
