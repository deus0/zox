// tst: flecs_spawn_ways, the ways of spawning a particle shaped entity (4 data components, 2 tags), and from what count a batch wins
//  - one at a time immediately, one at a time deferred (as our spawn systems do, the merge counted), in one ecs_bulk_init,
//      from a prefab one at a time immediately and deferred, from a prefab in bulk (it shares the velocity, colour and tags;
//      the instance sets its position and life)
//  - at 1, 10, 100 and 1000 entities a batch (flecs_spawn_ways_stress: 10000 and 50000), batches repeated so a run makes about 10000; the time is a
//      spawn's (a parent's with its child), in ns
//  - twice: alone, then with a child each (a non fragmenting parent: for bulk the children are spawned with an empty
//      parent, then set, as zox_bulk_parent does; a ChildOf one deferred is added for comparison)
//  - each way in a world of its own, a warm up then rounds interleaved, the median logged; no speed is asserted
//  - checks every way made the same entities with the same values, and the children's parents
//  - run: bash bsh/tst.sh flecs_spawn_ways, numbers: bash bsh/tests/perf.sh flecs_spawn_ways --release
#define zox_tst_sw_ways 9
// the ways of spawning; the names below in the same order
enum {
    zox_tst_sw_immediate,           // ecs_new, then each tag and value added
    zox_tst_sw_deferred,            // the same, commands merged at the end
    zox_tst_sw_table,               // ecs_new_w_table: straight into the table with all its ids, then the values set in place
    zox_tst_sw_bulk_one,            // ecs_bulk_init of one entity, a call each
    zox_tst_sw_bulk,                // ecs_bulk_init of the batch
    zox_tst_sw_prefab_immediate,
    zox_tst_sw_prefab_deferred,
    zox_tst_sw_prefab_bulk,
    zox_tst_sw_childof_deferred     // deferred, the child a ChildOf (with a child only)
};
const char* zox_tst_sw_names[zox_tst_sw_ways] = { "immediate", "deferred", "table", "bulk one", "bulk", "prefab immediate",
    "prefab deferred", "prefab bulk", "childof deferred" };
int zox_tst_sw_wrong = 0;

static inline int zox_tst_sw_is_prefab(int way) {
    return way == zox_tst_sw_prefab_immediate || way == zox_tst_sw_prefab_deferred || way == zox_tst_sw_prefab_bulk;
}

static inline int zox_tst_sw_is_deferred(int way) {
    return way == zox_tst_sw_deferred || way == zox_tst_sw_prefab_deferred || way == zox_tst_sw_childof_deferred;
}

static inline int zox_tst_sw_is_bulk(int way) {
    return way == zox_tst_sw_bulk || way == zox_tst_sw_prefab_bulk;
}

static ZoxTstWaysVec zox_tst_sw_positions[zox_tst_ways_max];
static float zox_tst_sw_lives[zox_tst_ways_max];
static ZoxTstWaysVec zox_tst_sw_velocities[zox_tst_ways_max];
static ZoxTstWaysColour zox_tst_sw_colours[zox_tst_ways_max];
static EcsParent zox_tst_sw_no_parents[zox_tst_ways_max];
static ecs_entity_t zox_tst_sw_parents[zox_tst_ways_max];   // the last batch's, to check their children
static ecs_entity_t zox_tst_sw_children[zox_tst_ways_max];

// a parent, one at a time: [prefab] from the prefab, else every component set here
static ecs_entity_t zox_tst_sw_parent(ZoxTstWays* f, int way, int j) {
    ecs_world_t* w = f->s;
    const ZoxTstWaysVec position = { j + 1, 0, 0 };
    const float life = zox_tst_ways_life;
    ecs_entity_t e;
    if (zox_tst_sw_is_prefab(way)) {
        e = ecs_new_w_pair(w, EcsIsA, f->prefab);
    } else if (way == zox_tst_sw_table) {
        e = ecs_new_w_table(w, f->table_parent);
        ecs_set_id(w, e, f->velocity, sizeof(ZoxTstWaysVec), &zox_tst_ways_velocity);
        ecs_set_id(w, e, f->colour, sizeof(ZoxTstWaysColour), &zox_tst_ways_colour);
    } else if (way == zox_tst_sw_bulk_one) {
        void* data[] = { NULL, NULL, (void*) &position, (void*) &zox_tst_ways_velocity, (void*) &life, (void*) &zox_tst_ways_colour };
        ecs_bulk_desc_t desc = { .count = 1, .data = data };
        desc.ids[0] = f->tag_a;
        desc.ids[1] = f->tag_b;
        desc.ids[2] = f->position;
        desc.ids[3] = f->velocity;
        desc.ids[4] = f->life;
        desc.ids[5] = f->colour;
        return ecs_bulk_init(w, &desc)[0];
    } else {
        e = ecs_new(w);
        ecs_add_id(w, e, f->tag_a);
        ecs_add_id(w, e, f->tag_b);
        ecs_set_id(w, e, f->velocity, sizeof(ZoxTstWaysVec), &zox_tst_ways_velocity);
        ecs_set_id(w, e, f->colour, sizeof(ZoxTstWaysColour), &zox_tst_ways_colour);
    }
    ecs_set_id(w, e, f->position, sizeof(ZoxTstWaysVec), &position);
    ecs_set_id(w, e, f->life, sizeof(float), &life);
    return e;
}

static ecs_entity_t zox_tst_sw_child(ZoxTstWays* f, int way, int j, ecs_entity_t parent) {
    ecs_world_t* w = f->s;
    const ZoxTstWaysVec position = { j + 1, 0, 0 };
    const float life = zox_tst_ways_life;
    ecs_entity_t c;
    if (zox_tst_sw_is_prefab(way)) {
        c = ecs_new_w_pair(w, EcsIsA, f->prefab_child);
    } else if (way == zox_tst_sw_table) {
        c = ecs_new_w_table(w, f->table_child);
    } else if (way == zox_tst_sw_bulk_one) {
        void* data[] = { NULL, (void*) &position, (void*) &life, NULL };
        ecs_bulk_desc_t desc = { .count = 1, .data = data };
        desc.ids[0] = f->tag_b;
        desc.ids[1] = f->position;
        desc.ids[2] = f->life;
        desc.ids[3] = ecs_id(EcsParent);
        c = ecs_bulk_init(w, &desc)[0];
    } else {
        c = ecs_new(w);
        ecs_add_id(w, c, f->tag_b);
    }
    if (way != zox_tst_sw_bulk_one) {
        ecs_set_id(w, c, f->position, sizeof(ZoxTstWaysVec), &position);
        ecs_set_id(w, c, f->life, sizeof(float), &life);
    }
    if (way == zox_tst_sw_childof_deferred) {
        ecs_add_pair(w, c, EcsChildOf, parent);
    } else {
        ecs_set(w, c, EcsParent, { parent });
    }
    return c;
}

// a batch of n, in bulk: the parents, then their children
static void zox_tst_sw_bulk_batch(ZoxTstWays* f, int prefab, int n, int child) {
    for (int j = 0; j < n; j++) {
        zox_tst_sw_positions[j] = (ZoxTstWaysVec) { j + 1, 0, 0 };
        zox_tst_sw_lives[j] = zox_tst_ways_life;
        if (!prefab) {
            zox_tst_sw_velocities[j] = zox_tst_ways_velocity;
            zox_tst_sw_colours[j] = zox_tst_ways_colour;
        }
    }
    ecs_bulk_desc_t desc = { .count = n };
    if (prefab) {
        void* data[] = { NULL, zox_tst_sw_positions, zox_tst_sw_lives };
        desc.ids[0] = ecs_pair(EcsIsA, f->prefab);
        desc.ids[1] = f->position;
        desc.ids[2] = f->life;
        desc.data = data;
        memcpy(zox_tst_sw_parents, ecs_bulk_init(f->w, &desc), n * sizeof(ecs_entity_t));
    } else {
        void* data[] = { NULL, NULL, zox_tst_sw_positions, zox_tst_sw_velocities, zox_tst_sw_lives, zox_tst_sw_colours };
        desc.ids[0] = f->tag_a;
        desc.ids[1] = f->tag_b;
        desc.ids[2] = f->position;
        desc.ids[3] = f->velocity;
        desc.ids[4] = f->life;
        desc.ids[5] = f->colour;
        desc.data = data;
        memcpy(zox_tst_sw_parents, ecs_bulk_init(f->w, &desc), n * sizeof(ecs_entity_t));
    }
    if (!child) {
        return;
    }
    ecs_bulk_desc_t kids = { .count = n };
    void* kid_data[] = { NULL, zox_tst_sw_positions, zox_tst_sw_lives, zox_tst_sw_no_parents };
    kids.ids[0] = prefab ? ecs_pair(EcsIsA, f->prefab_child) : f->tag_b;
    kids.ids[1] = f->position;
    kids.ids[2] = f->life;
    kids.ids[3] = ecs_id(EcsParent);
    kids.data = kid_data;
    memcpy(zox_tst_sw_children, ecs_bulk_init(f->w, &kids), n * sizeof(ecs_entity_t));
    for (int j = 0; j < n; j++) {
        ecs_set(f->w, zox_tst_sw_children[j], EcsParent, { zox_tst_sw_parents[j] });
    }
}

// a batch of n one at a time
static void zox_tst_sw_single_batch(ZoxTstWays* f, int way, int n, int child) {
    if (zox_tst_sw_is_deferred(way)) {
        zox_tst_ways_defer_begin(f);
    }
    for (int j = 0; j < n; j++) {
        const ecs_entity_t e = zox_tst_sw_parent(f, way, j);
        zox_tst_sw_parents[j] = e;
        if (child) {
            zox_tst_sw_children[j] = zox_tst_sw_child(f, way, j, e);
        }
    }
    if (zox_tst_sw_is_deferred(way)) {
        zox_tst_ways_defer_end(f);
    }
}

// one run of a way in a world of its own: reps batches of n, ns a spawn; and checks what it made
static double zox_tst_sw_run(int way, int n, int child) {
    ZoxTstWays f = zox_tst_ways_world();
    const int reps = child ? (zox_tst_ways_reps(n) + 1) / 2 : zox_tst_ways_reps(n);     // children double the work
    if (way == zox_tst_sw_table) {
        // the tables a whole entity and its child live in: a template made and deleted, its table stays (not timed)
        const ecs_entity_t id_list[] = { f.tag_a, f.tag_b, f.position, f.velocity, f.life, f.colour };
        ecs_entity_t t = ecs_new(f.w);
        for (int i = 0; i < 6; i++) {
            ecs_add_id(f.w, t, id_list[i]);
        }
        f.table_parent = ecs_get_table(f.w, t);
        ecs_delete(f.w, t);
        t = ecs_new(f.w);
        ecs_add_id(f.w, t, f.tag_b);
        ecs_add_id(f.w, t, f.position);
        ecs_add_id(f.w, t, f.life);
        ecs_add_id(f.w, t, ecs_id(EcsParent));
        f.table_child = ecs_get_table(f.w, t);
        ecs_delete(f.w, t);
    }
    const double start = zox_observer_now_ms();
    for (int r = 0; r < reps; r++) {
        if (zox_tst_sw_is_bulk(way)) {
            zox_tst_sw_bulk_batch(&f, way == zox_tst_sw_prefab_bulk, n, child);
        } else {
            zox_tst_sw_single_batch(&f, way, n, child);
        }
    }
    const double ms = zox_observer_now_ms() - start;
    const long made = (long) reps * n * (child ? 2 : 1);
    const ZoxTstWaysSum sum = zox_tst_ways_sum(&f);
    const double expected_x = (child ? 2.0 : 1.0) * reps * ((double) n * (n + 1) / 2);
    int wrong = sum.count != made || sum.position_x != expected_x || sum.life != made * zox_tst_ways_life;
    for (int j = 0; j < n; j++) {
        const ecs_entity_t e = zox_tst_sw_parents[j];
        wrong += !ecs_has_id(f.w, e, f.tag_a) || !ecs_has_id(f.w, e, f.tag_b);
        wrong += !ecs_has_id(f.w, e, f.velocity) || !ecs_has_id(f.w, e, f.colour);
        if (child) {
            wrong += ecs_get_parent(f.w, zox_tst_sw_children[j]) != e;
        }
    }
    if (wrong) {
        zox_logw("[tst] flecs_spawn_ways %s n [%i] child [%i]: made [%li] of [%li], position sum [%.0f] of [%.0f]", zox_tst_sw_names[way],
            n, child, sum.count, made, sum.position_x, expected_x);
    }
    zox_tst_sw_wrong += wrong != 0;
    ecs_fini(f.w);
    return ms * 1000000.0 / ((double) reps * n);
}

byte zox_tst_spawn_ways_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_spawn_ways_go(const int* sizes, int count) {
    for (int child = 0; child < 2; child++) {
        zox_log("[tst] [metric] flecs_spawn_ways %s, ns a spawn, release for numbers, median of [%i] rounds:", child ? "each with a child" : "alone",
            zox_tst_ways_rounds);
        for (int s = 0; s < count; s++) {
            const int n = sizes[s];
            double ns[zox_tst_sw_ways][zox_tst_ways_rounds];
            for (int round = -1; round < zox_tst_ways_rounds; round++) {     // -1 warms up
                for (int way = 0; way < zox_tst_sw_ways; way++) {
                    if (way == zox_tst_sw_childof_deferred && !child) {
                        continue;
                    }
                    const double v = zox_tst_sw_run(way, n, child);
                    if (round >= 0) {
                        ns[way][round] = v;
                    }
                }
            }
            char line[512];
            int length = 0;
            for (int way = 0; way < zox_tst_sw_ways; way++) {
                if (way == zox_tst_sw_childof_deferred && !child) {
                    continue;
                }
                const double median = zox_tst_ways_median(ns[way], zox_tst_ways_rounds);
                length += snprintf(line + length, sizeof(line) - length, "%s [%.0f], ", zox_tst_sw_names[way], median);
                char what[96];
                snprintf(what, sizeof(what), "spawn%s %s %i", child ? " child" : "", zox_tst_sw_names[way], n);
                zox_tst_ways_perf_name(what);
                zox_tst_perf(what, median, "ns");
            }
            zox_log("[tst] [metric] flecs_spawn_ways n [%i]: %s", n, line);
        }
    }
    zox_tst_check(!zox_tst_sw_wrong, "[%i] runs made other entities than the others", zox_tst_sw_wrong);
}

void zox_tst_spawn_ways_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_perf_total;
    zox_tst_spawn_ways_go(zox_tst_ways_perf_sizes, sizeof(zox_tst_ways_perf_sizes) / sizeof(int));
}

// the same at 10000 and 50000 a batch: out of the suites, run by hand
void zox_tst_spawn_ways_stress_check(ecs* world) {
    (void) world;
    zox_tst_ways_total = zox_tst_ways_stress_total;
    zox_tst_spawn_ways_go(zox_tst_ways_stress_sizes, sizeof(zox_tst_ways_stress_sizes) / sizeof(int));
}
