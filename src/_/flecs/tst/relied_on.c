// tst: flecs_*, what the engine takes for granted of flecs, each in a world of its own, a few milliseconds
//  - they pass on plain flecs too, but for flecs_dead_name, flecs_reused_target and flecs_left_table: what a newer flecs must keep right (doc/flecs/patches.md)
//  - run: bash bsh/tst.sh flecs_command_order
#define zox_tst_flecs_value_desc { .type = { .size = sizeof(int), .alignment = sizeof(int) } }

static entity zox_tst_flecs_value(ecs* world) {
    return ecs_component_init(world, &(ecs_component_desc_t) zox_tst_flecs_value_desc);
}

static void zox_tst_flecs_set(ecs* world, entity e, entity value, int number) {
    ecs_set_id(world, e, value, sizeof(number), &number);
}

// -1 without one
static int zox_tst_flecs_get(const ecs* world, entity e, entity value) {
    const int* number = ecs_get_id(world, e, value);
    return number ? *number : -1;
}

// what an observer or a hook saw, in order
#define zox_tst_flecs_seen_max 16
typedef struct {
    entity value;                               // read as it's seen, 0 for none
    int count;
    entity e[zox_tst_flecs_seen_max];
    entity event[zox_tst_flecs_seen_max];
    entity id[zox_tst_flecs_seen_max];
    int number[zox_tst_flecs_seen_max];
} zox_tst_flecs_seen;

static void zox_tst_flecs_see(ecs_iter_t* it) {
    zox_tst_flecs_seen* seen = it->ctx;
    for (int i = 0; i < it->count && seen->count < zox_tst_flecs_seen_max; i++) {
        seen->e[seen->count] = it->entities[i];
        seen->event[seen->count] = it->event;
        seen->id[seen->count] = it->ids[0];
        seen->number[seen->count] = seen->value ? zox_tst_flecs_get(it->world, it->entities[i], seen->value) : 0;
        seen->count++;
    }
}

// a multi threaded system in a phase
static entity zox_tst_flecs_system(ecs* world, ecs_iter_action_t callback, const char* expr, entity phase, void* ctx) {
    return ecs_system_init(world, &(ecs_system_desc_t) {
        .entity = zox_system_entity(world, 0, NULL, phase), .query.expr = expr, .callback = callback,
        .multi_threaded = 1, .ctx = ctx });
}

// tst: flecs_command_order, queued commands land in the order they were made, a worker's after those of the ones before it
//  - a tag added and taken off in one merge isn't there, taken off and added it is, one that fragments or not
//  - the last of two sets stays
//  - the main thread's commands land first whenever they were made: one it adds and a worker removes is gone
//  - what's queued for an entity deleted before it in the queue is dropped
void zox_tst_flecs_command_order_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    ecs_set_stage_count(world, 2);
    const entity value = zox_tst_flecs_value(world);
    for (byte fragments = 0; fragments < 2; fragments++) {
        const entity tag = ecs_new(world);
        if (!fragments) {
            ecs_add_id(world, tag, EcsDontFragment);
        }
        const entity off = ecs_new(world), on = ecs_new(world), worker_off = ecs_new(world), worker_on = ecs_new(world);
        const entity dead = ecs_new(world);
        ecs_add_id(world, on, tag);
        ecs_add_id(world, worker_on, tag);
        ecs_readonly_begin(world, true);
        ecs* first = ecs_get_stage(world, 0);
        ecs* second = ecs_get_stage(world, 1);
        ecs_remove_id(second, worker_off, tag);
        ecs_add_id(second, worker_on, tag);
        ecs_add_id(first, worker_off, tag);
        ecs_remove_id(first, worker_on, tag);
        ecs_add_id(first, off, tag);
        ecs_remove_id(first, off, tag);
        ecs_remove_id(first, on, tag);
        ecs_add_id(first, on, tag);
        zox_tst_flecs_set(first, on, value, 1);
        zox_tst_flecs_set(first, on, value, 2);
        ecs_delete(first, dead);
        ecs_add_id(first, dead, tag);
        zox_tst_flecs_set(second, dead, value, 3);
        zox_tst_check(ecs_has_id(world, on, tag) && !ecs_has_id(world, off, tag), "a queued command landed before the merge");
        ecs_readonly_end(world);
        const char* kind = fragments ? "tag" : "non fragmenting tag";
        zox_tst_check(!ecs_has_id(world, off, tag), "a %s added then removed is there", kind);
        zox_tst_check(ecs_has_id(world, on, tag), "a %s removed then added isn't there", kind);
        zox_tst_check(zox_tst_flecs_get(world, on, value) == 2, "the last of two sets lost, it's [%i]", zox_tst_flecs_get(world, on, value));
        zox_tst_check(!ecs_has_id(world, worker_off, tag), "a %s the main thread added stayed, a worker removed it", kind);
        zox_tst_check(ecs_has_id(world, worker_on, tag), "a %s a worker added is gone, the main thread removed it", kind);
        zox_tst_check(!ecs_is_alive(world, dead), "a queued add or set brought a deleted entity back");
    }
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}

// tst: flecs_barrier, a set in a system is seen after a barrier in the same frame, and not before it
//  - as zox_phase_barrier makes one: a staged write of a tag and a reader of it, no main thread
//  - with 4 threads, on an entity that has the component already
typedef struct {
    entity value;
    entity target;
    int early;
    int late;
} zox_tst_flecs_barrier;

static void zox_tst_flecs_barrier_write(ecs_iter_t* it) {
    const zox_tst_flecs_barrier* barrier = it->ctx;
    zox_tst_flecs_set(it->stage, barrier->target, barrier->value, 7);
}

static void zox_tst_flecs_barrier_early(ecs_iter_t* it) {
    zox_tst_flecs_barrier* barrier = it->ctx;
    barrier->early = zox_tst_flecs_get(it->stage, barrier->target, barrier->value);
}

static void zox_tst_flecs_barrier_late(ecs_iter_t* it) {
    zox_tst_flecs_barrier* barrier = it->ctx;
    barrier->late = zox_tst_flecs_get(it->stage, barrier->target, barrier->value);
}

void zox_tst_flecs_barrier_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_init();
    zox_tst_flecs_barrier barrier = { .value = zox_tst_flecs_value(world), .target = ecs_new(world) };
    zox_tst_flecs_set(world, barrier.target, barrier.value, 1);
    const entity walker = ecs_entity(world, { .name = "Walker" });
    ecs_add_id(world, ecs_new(world), walker);
    const entity sync = ecs_entity(world, { .name = "Sync" });
    ecs_add_id(world, ecs_new(world), sync);
    entity phases[5];
    for (byte i = 0; i < 5; i++) {
        phases[i] = ecs_new_w_id(world, EcsPhase);
        ecs_add_pair(world, phases[i], EcsDependsOn, i ? phases[i - 1] : EcsOnUpdate);
    }
    zox_tst_flecs_system(world, zox_tst_flecs_barrier_write, "[none] Walker", phases[0], &barrier);
    zox_tst_flecs_system(world, zox_tst_flecs_barrier_early, "[none] Walker", phases[1], &barrier);
    zox_tst_flecs_system(world, zox_barrier_system, "[out] Sync()", phases[2], NULL);
    zox_tst_flecs_system(world, zox_barrier_system, "[none] Sync", phases[3], NULL);
    zox_tst_flecs_system(world, zox_tst_flecs_barrier_late, "[none] Walker", phases[4], &barrier);
    ecs_set_threads(world, 4);
    ecs_progress(world, 0);
    zox_tst_check(barrier.early == 1, "a set was seen before a merge, [%i]", barrier.early);
    zox_tst_check(barrier.late == 7, "a set wasn't seen after the barrier, [%i]", barrier.late);
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}

// tst: flecs_worker_rows, between merges one worker has an entity in every system (doc/engine/thread_safety.md)
//  - 3 systems with other queries in 2 phases, their entities in tables of 100, 37 and 3
//  - each entity is walked once by each, and a system with no terms runs once on every worker
#define zox_tst_flecs_threads 4
#define zox_tst_flecs_rows 140
typedef struct {
    entity first;
    byte walked[zox_tst_flecs_rows];
    int worker[zox_tst_flecs_rows];
} zox_tst_flecs_walk;

static void zox_tst_flecs_walk_rows(ecs_iter_t* it) {
    zox_tst_flecs_walk* walk = it->ctx;
    for (int i = 0; i < it->count; i++) {
        const uint row = (uint) (it->entities[i] - walk->first);
        walk->walked[row]++;
        walk->worker[row] = ecs_stage_get_id(it->stage);
    }
}

static void zox_tst_flecs_walk_none(ecs_iter_t* it) {
    byte* ran = it->ctx;
    ran[ecs_stage_get_id(it->stage)]++;
}

void zox_tst_flecs_worker_rows_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_init();
    const entity all = ecs_entity(world, { .name = "All" });
    const entity some = ecs_entity(world, { .name = "Some" });
    const entity few = ecs_entity(world, { .name = "Few" });
    static zox_tst_flecs_walk walks[3];
    memset(walks, 0, sizeof(walks));
    for (int i = 0; i < zox_tst_flecs_rows; i++) {
        const entity e = ecs_new_w_id(world, all);
        if (i >= 100) {
            ecs_add_id(world, e, some);
        }
        if (i >= 137) {
            ecs_add_id(world, e, few);
        }
        for (byte j = 0; !i && j < 3; j++) {
            walks[j].first = e;
        }
    }
    const entity phase = ecs_new_w_id(world, EcsPhase);
    ecs_add_pair(world, phase, EcsDependsOn, EcsOnUpdate);
    byte ran[zox_tst_flecs_threads] = { 0 };
    zox_tst_flecs_system(world, zox_tst_flecs_walk_rows, "[none] All", EcsOnUpdate, &walks[0]);
    zox_tst_flecs_system(world, zox_tst_flecs_walk_none, NULL, EcsOnUpdate, ran);
    zox_tst_flecs_system(world, zox_tst_flecs_walk_rows, "[none] Some, [none] All", phase, &walks[1]);
    zox_tst_flecs_system(world, zox_tst_flecs_walk_rows, "[none] All, [none] !Few", phase, &walks[2]);
    ecs_set_threads(world, zox_tst_flecs_threads);
    ecs_progress(world, 0);
    int wrong = 0, moved = 0, busy = 0;
    for (int i = 0; i < zox_tst_flecs_rows; i++) {
        wrong += walks[0].walked[i] != 1 || walks[1].walked[i] != (i >= 100) || walks[2].walked[i] != (i < 137);
        moved += (i >= 100 && walks[1].worker[i] != walks[0].worker[i]) || (i < 137 && walks[2].worker[i] != walks[0].worker[i]);
        busy |= 1 << walks[0].worker[i];
    }
    zox_tst_check(!wrong, "[%i] entities weren't walked once by each system", wrong);
    zox_tst_check(!moved, "[%i] entities went to another worker in the next system", moved);
    zox_tst_check(busy == (1 << zox_tst_flecs_threads) - 1, "the entities went to workers [%x] of 4", busy);
    for (byte i = 0; i < zox_tst_flecs_threads; i++) {
        zox_tst_check(ran[i] == 1, "a system with no terms ran [%i] times on worker [%i]", ran[i], i);
    }
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}

// tst: flecs_cascade_order, a tree deleted from its root, fragmenting and not
//  - a removal observer hears each entity once, alive still and with its value to read, a child before its parent
//  - a link's on_remove hook hears of its target's end, once, for the entity that held it (what zox_on_unlink stands on)
void zox_tst_flecs_cascade_order_check(ecs* game_world) {
    (void) game_world;
    for (byte fragments = 0; fragments < 2; fragments++) {
        ecs* world = ecs_mini();
        const entity value = zox_tst_flecs_value(world);
        const entity link = ecs_component_init(world, &(ecs_component_desc_t) { .type = { .size = 1, .alignment = 1 } });
        ecs_add_id(world, link, EcsExclusive);
        ecs_add_id(world, link, EcsDontFragment);
        zox_tst_flecs_seen unlinked = { 0 };
        ecs_set_hooks_id(world, link, &(ecs_type_hooks_t) { .on_remove = zox_tst_flecs_see, .ctx = &unlinked });
        entity tree[3];
        for (byte i = 0; i < 3; i++) {
            tree[i] = ecs_new(world);
            zox_tst_flecs_set(world, tree[i], value, 10 + i);
            if (i && fragments) {
                ecs_add_pair(world, tree[i], EcsChildOf, tree[i - 1]);
            } else if (i) {
                ecs_set(world, tree[i], EcsParent, { tree[i - 1] });
            }
        }
        const entity holder = ecs_new(world);
        ecs_add_pair(world, holder, link, tree[2]);
        zox_tst_flecs_seen gone = { .value = value };
        ecs_observer(world, { .query.terms = {{ .id = value }}, .events = { EcsOnRemove }, .callback = zox_tst_flecs_see, .ctx = &gone });
        ecs_delete(world, tree[0]);
        const char* kind = fragments ? "ChildOf" : "non fragmenting";
        zox_tst_check(gone.count == 3, "%s, [%i] removals heard, not 3", kind, gone.count);
        for (byte i = 0; i < 3 && gone.count == 3; i++) {
            zox_tst_check(gone.e[i] == tree[2 - i], "%s, removal [%i] is of [%llu], not a child before its parent", kind, i,
                (unsigned long long) gone.e[i]);
            zox_tst_check(gone.number[i] == 12 - i, "%s, removal [%i] read the value [%i]", kind, i, gone.number[i]);
        }
        zox_tst_check(unlinked.count == 1 && unlinked.e[0] == holder, "%s, the link's hook ran [%i] times", kind, unlinked.count);
        zox_tst_check((uint) ECS_PAIR_SECOND(unlinked.id[0]) == (uint) tree[2], "%s, the link's hook got another target", kind);
        zox_tst_check(ecs_is_alive(world, holder) && !ecs_get_target(world, holder, link, 0), "%s, the link is still there", kind);
        zox_tst_check(!ecs_fini(world), "the world didn't end well");
    }
}

// tst: flecs_up_terms, a query on a parent's value finds its children, fragmenting and not, cached and not
//  - and follows it: the value changed, the child given to another parent, the value taken off, the parent moved table
static int zox_tst_flecs_up_count(ecs_query_t* query, int* number) {
    int count = 0;
    *number = -1;
    ecs_iter_t it = ecs_query_iter(query->world, query);
    while (ecs_query_next(&it)) {
        const int* value = ecs_field_w_size(&it, sizeof(int), 0);
        count += it.count;
        *number = value ? *value : -1;
    }
    return count;
}

static void zox_tst_flecs_parent(ecs* world, entity e, entity parent, byte fragments) {
    if (fragments) {
        ecs_add_pair(world, e, EcsChildOf, parent);
    } else {
        ecs_set(world, e, EcsParent, { parent });
    }
}

void zox_tst_flecs_up_terms_check(ecs* game_world) {
    (void) game_world;
    for (byte way = 0; way < 4; way++) {
        const byte fragments = way & 1;
        const byte cached = way >> 1;
        ecs* world = ecs_mini();
        const entity value = zox_tst_flecs_value(world);
        const entity tag = ecs_new(world), other = ecs_new(world);
        const entity parent = ecs_new(world), next = ecs_new(world), bare = ecs_new(world);
        ecs_query_t* query = ecs_query(world, {
            .terms = {{ .id = value, .src.id = EcsUp, .trav = EcsChildOf, .inout = EcsIn }, { .id = tag }},
            .cache_kind = cached ? EcsQueryCacheAuto : EcsQueryCacheNone });
        const entity child = ecs_new_w_id(world, tag);
        zox_tst_flecs_parent(world, child, parent, fragments);
        int number, count;
        #define zox_tst_flecs_up_expect(count_, number_, when) \
            count = zox_tst_flecs_up_count(query, &number); \
            zox_tst_check(count == (count_) && number == (number_), "%s %s, %s: [%i] children with [%i]", \
                cached ? "cached" : "uncached", fragments ? "ChildOf" : "non fragmenting", when, count, number)
        zox_tst_flecs_up_expect(0, -1, "a parent without the value");
        zox_tst_flecs_set(world, parent, value, 1);
        zox_tst_flecs_up_expect(1, 1, "the value set");
        zox_tst_flecs_set(world, parent, value, 2);
        zox_tst_flecs_up_expect(1, 2, "the value changed");
        ecs_add_id(world, parent, other);
        zox_tst_flecs_up_expect(1, 2, "the parent moved table");
        zox_tst_flecs_set(world, next, value, 3);
        zox_tst_flecs_parent(world, child, next, fragments);
        zox_tst_flecs_up_expect(1, 3, "given to another parent");
        zox_tst_flecs_parent(world, child, bare, fragments);
        zox_tst_flecs_up_expect(0, -1, "given to a parent without the value");
        zox_tst_flecs_parent(world, child, parent, fragments);
        ecs_remove_id(world, parent, value);
        zox_tst_flecs_up_expect(0, -1, "the value taken off");
        ecs_query_fini(query);
        zox_tst_check(!ecs_fini(world), "the world didn't end well");
    }
}

// tst: flecs_by_depth, a cascade term gives parents before their children, each with its own parent's value (root_place3_system stands on it)
//  - trees made from their tips up, so no order of ids or tables helps, fragmenting and not, and once one is moved deeper
static void zox_tst_flecs_by_depth_walk(ecs* world, ecs_query_t* query, entity value, const entity* e, const int* up, int count, const char* when) {
    int seen = 0, late = 0, wrong = 0;
    byte done[8] = { 0 };
    ecs_iter_t it = ecs_query_iter(world, query);
    while (ecs_query_next(&it)) {
        const int* parent_value = ecs_field_w_size(&it, sizeof(int), 0);
        for (int i = 0; i < it.count; i++) {
            for (int j = 0; j < count; j++) {
                if (it.entities[i] == e[j]) {
                    seen++;
                    done[j] = 1;
                    late += up[up[j]] >= 0 && !done[up[j]];
                    wrong += *parent_value != zox_tst_flecs_get(world, e[up[j]], value);
                }
            }
        }
    }
    zox_tst_check(seen == count - 1 && !late && !wrong, "%s: [%i] of [%i] given, [%i] before their parent, [%i] with another's value", when,
        seen, count - 1, late, wrong);
}

void zox_tst_flecs_by_depth_check(ecs* game_world) {
    (void) game_world;
    for (byte fragments = 0; fragments < 2; fragments++) {
        ecs* world = ecs_mini();
        const entity value = zox_tst_flecs_value(world);
        ecs_query_t* query = ecs_query(world, { .terms = {
            { .id = value, .src.id = EcsUp | EcsCascade, .trav = EcsChildOf, .inout = EcsIn }, { .id = value } }, .cache_kind = EcsQueryCacheAuto });
        // 5 is the root: 5 > 4 > 3 > 0 and 5 > 2 > 1
        int up[6] = { 3, 2, 5, 4, 5, -1 };
        entity e[6];
        for (int i = 0; i < 6; i++) {
            e[i] = ecs_new(world);
            zox_tst_flecs_set(world, e[i], value, 40 + i);
        }
        for (int i = 0; i < 5; i++) {
            zox_tst_flecs_parent(world, e[i], e[up[i]], fragments);
        }
        zox_tst_flecs_by_depth_walk(world, query, value, e, up, 6, fragments ? "ChildOf" : "non fragmenting");
        up[2] = 0;      // the short branch onto the long one's tip
        zox_tst_flecs_parent(world, e[2], e[0], fragments);
        zox_tst_flecs_by_depth_walk(world, query, value, e, up, 6, fragments ? "ChildOf, moved" : "non fragmenting, moved");
        ecs_query_fini(query);
        zox_tst_check(!ecs_fini(world), "the world didn't end well");
    }
}

// tst: flecs_prefab_values, what an instance gets of its prefab
//  - a copy of its value, its own after; an inherited one it reads from the prefab; none of one not passed on
//  - its children and their children with copies of their values, fragmenting and not
//  - queued with a set of its own, the set wins over the prefab's value
void zox_tst_flecs_prefab_values_check(ecs* game_world) {
    (void) game_world;
    for (byte fragments = 0; fragments < 2; fragments++) {
        const char* kind = fragments ? "ChildOf" : "non fragmenting";
        ecs* world = ecs_mini();
        const entity copied = zox_tst_flecs_value(world), inherited = zox_tst_flecs_value(world), kept = zox_tst_flecs_value(world);
        ecs_add_pair(world, inherited, EcsOnInstantiate, EcsInherit);
        ecs_add_pair(world, kept, EcsOnInstantiate, EcsDontInherit);
        entity prefabs[3];
        for (byte i = 0; i < 3; i++) {
            prefabs[i] = ecs_new_w_id(world, EcsPrefab);
            zox_tst_flecs_set(world, prefabs[i], copied, 20 + i);
            if (i) {
                zox_tst_flecs_parent(world, prefabs[i], prefabs[i - 1], fragments);
            }
        }
        zox_tst_flecs_set(world, prefabs[0], inherited, 5);
        zox_tst_flecs_set(world, prefabs[0], kept, 6);
        const entity e = ecs_new_w_pair(world, EcsIsA, prefabs[0]);
        ecs_readonly_begin(world, false);
        ecs* stage = ecs_get_stage(world, 0);
        const entity queued = ecs_new_w_pair(stage, EcsIsA, prefabs[0]);
        zox_tst_flecs_set(stage, queued, copied, 9);
        ecs_readonly_end(world);
        zox_tst_check(zox_tst_flecs_get(world, queued, copied) == 9, "%s, its own queued set gave [%i]", kind,
            zox_tst_flecs_get(world, queued, copied));
        zox_tst_flecs_set(world, prefabs[0], copied, 30);
        zox_tst_flecs_set(world, prefabs[0], inherited, 31);
        zox_tst_check(ecs_owns_id(world, e, copied) && zox_tst_flecs_get(world, e, copied) == 20, "%s, its copy is [%i]", kind,
            zox_tst_flecs_get(world, e, copied));
        zox_tst_check(!ecs_owns_id(world, e, inherited) && zox_tst_flecs_get(world, e, inherited) == 31,
            "%s, its inherited value is [%i]", kind, zox_tst_flecs_get(world, e, inherited));
        zox_tst_check(!ecs_has_id(world, e, kept), "%s, it has a value its prefab keeps", kind);
        zox_tst_check(!ecs_has_id(world, e, EcsPrefab), "%s, an instance is a prefab", kind);
        const entity instances[2] = { e, queued };
        for (byte i = 0; i < 2; i++) {
            entity parent = instances[i];
            for (byte depth = 1; depth < 3; depth++) {
                ecs_iter_t it = ecs_children(world, parent);
                entity child = 0;
                int count = 0;
                while (ecs_children_next(&it)) {
                    count += it.count;
                    child = it.count ? it.entities[0] : child;
                }
                zox_tst_check(count == 1, "%s, [%i] children at depth [%i]", kind, count, depth);
                if (count != 1) {
                    break;
                }
                zox_tst_check(child != prefabs[depth] && zox_tst_flecs_get(world, child, copied) == 20 + depth &&
                    !ecs_has_id(world, child, EcsPrefab), "%s, the child at depth [%i] has [%i]", kind, depth,
                    zox_tst_flecs_get(world, child, copied));
                parent = child;
            }
        }
        zox_tst_check(!ecs_fini(world), "the world didn't end well");
    }
}

// tst: flecs_recycled_id, an entity with a deleted one's id is another one
//  - the old handle is dead, the id alone gives the new one (zox_unlink_hook asks for it)
//  - none of its tags, links or links to it carry over, and what's queued for the old handle doesn't reach the new one
void zox_tst_flecs_recycled_id_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity tag = ecs_new(world), link = ecs_new(world), solid = ecs_new(world);
    ecs_add_id(world, link, EcsDontFragment);
    const entity target = ecs_new(world), holder = ecs_new(world);
    const entity old = ecs_new_w_id(world, tag);
    ecs_add_pair(world, old, link, target);
    ecs_add_pair(world, holder, link, old);
    ecs_add_pair(world, holder, solid, old);
    ecs_delete(world, old);
    zox_tst_check(!ecs_get_alive(world, (uint) old), "a deleted entity's id gave a live one");
    const entity e = ecs_new(world);
    zox_tst_check((uint) e == (uint) old && e != old, "the id wasn't used again with a new generation");
    zox_tst_check(!ecs_is_alive(world, old) && !ecs_is_valid(world, old) && ecs_is_alive(world, e), "the old handle is alive");
    zox_tst_check(ecs_get_alive(world, (uint) old) == e, "the id didn't give the entity that has it now");
    zox_tst_check(!ecs_has_id(world, e, tag) && !ecs_get_target(world, e, link, 0), "it began with the old one's tag or link");
    zox_tst_check(!ecs_has_pair(world, holder, link, e) && !ecs_has_pair(world, holder, solid, e), "a link to the old one is to it now");
    ecs_readonly_begin(world, false);
    ecs* stage = ecs_get_stage(world, 0);
    const entity soon = ecs_new(world);
    ecs_delete(stage, soon);
    ecs_add_id(stage, soon, tag);
    ecs_add_pair(stage, soon, link, target);
    ecs_readonly_end(world);
    const entity after = ecs_new(world);
    zox_tst_check((uint) after == (uint) soon && !ecs_has_id(world, after, tag) && !ecs_has_pair(world, after, link, target),
        "what was queued for a deleted entity went to the next with its id");
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}

// tst: flecs_link_change, an exclusive link given another target: the old one leaves, the new one comes, each heard once
//  - fragmenting and not, at once and queued
//  - the same target again is no change
void zox_tst_flecs_link_change_check(ecs* game_world) {
    (void) game_world;
    for (byte way = 0; way < 4; way++) {
        const byte fragments = way & 1;
        const byte queued = way >> 1;
        ecs* world = ecs_mini();
        const entity link = ecs_new_w_id(world, EcsExclusive);
        if (!fragments) {
            ecs_add_id(world, link, EcsDontFragment);
        }
        const entity from = ecs_new(world), to = ecs_new(world), e = ecs_new(world);
        ecs_add_pair(world, e, link, from);
        zox_tst_flecs_seen seen = { 0 };
        ecs_observer(world, { .query.terms = {{ .id = ecs_pair(link, EcsWildcard) }}, .events = { EcsOnAdd, EcsOnRemove },
            .callback = zox_tst_flecs_see, .ctx = &seen });
        for (byte again = 0; again < 2; again++) {
            if (queued) {
                ecs_readonly_begin(world, false);
            }
            ecs_add_pair(queued ? ecs_get_stage(world, 0) : world, e, link, to);
            if (queued) {
                ecs_readonly_end(world);
            }
        }
        int left = 0, came = 0;
        for (int i = 0; i < seen.count; i++) {
            left += seen.event[i] == EcsOnRemove && seen.id[i] == ecs_pair(link, from);
            came += seen.event[i] == EcsOnAdd && seen.id[i] == ecs_pair(link, to);
        }
        zox_tst_check(left == 1 && came == 1 && seen.count == 2, "%s %s: the old target left [%i] times, the new came [%i], [%i] heard",
            fragments ? "fragmenting" : "non fragmenting", queued ? "queued" : "at once", left, came, seen.count);
        zox_tst_check(ecs_get_target(world, e, link, 0) == to && !ecs_get_target(world, e, link, 1) &&
            !ecs_has_pair(world, e, link, from), "way [%i], it doesn't link to the new target alone", way);
        zox_tst_check(!ecs_fini(world), "the world didn't end well");
    }
}

// tst: flecs_event_tag, an event as the engine makes one: a non fragmenting tag, its observer takes it off again
//  - heard once each time it's added, and gone after; one that's already on isn't heard again
//  - with a second term only where that's there too, in the same merge or before
//  - a disabled entity isn't heard, but by an observer that asks for them
typedef struct {
    entity tag;
    int heard;
    byte keep;
} zox_tst_flecs_event;

static void zox_tst_flecs_event_heard(ecs_iter_t* it) {
    zox_tst_flecs_event* event = it->ctx;
    for (int i = 0; i < it->count; i++) {
        event->heard++;
        if (!event->keep) {
            ecs_remove_id(it->stage, it->entities[i], event->tag);
        }
    }
}

void zox_tst_flecs_event_tag_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity value = zox_tst_flecs_value(world);
    const entity tag = ecs_new_w_id(world, EcsDontFragment), kept = ecs_new_w_id(world, EcsDontFragment);
    zox_tst_flecs_event event = { .tag = tag }, disabled = { .tag = kept, .keep = 1 }, enabled = { .tag = kept, .keep = 1 };
    ecs_observer(world, { .query.terms = {{ .id = tag, .inout = EcsInOutNone }, { .id = value, .inout = EcsIn }},
        .events = { EcsOnAdd }, .callback = zox_tst_flecs_event_heard, .ctx = &event });
    ecs_observer(world, { .query = { .terms = {{ .id = kept, .inout = EcsInOutNone }}, .flags = EcsQueryMatchDisabled },
        .events = { EcsOnAdd }, .callback = zox_tst_flecs_event_heard, .ctx = &disabled });
    ecs_observer(world, { .query.terms = {{ .id = kept, .inout = EcsInOutNone }},
        .events = { EcsOnAdd }, .callback = zox_tst_flecs_event_heard, .ctx = &enabled });
    const entity e = ecs_new(world);
    ecs_add_id(world, e, tag);
    zox_tst_check(!event.heard && ecs_has_id(world, e, tag), "an event was heard without its second term");
    ecs_remove_id(world, e, tag);
    zox_tst_flecs_set(world, e, value, 1);
    for (byte i = 0; i < 3; i++) {
        ecs_readonly_begin(world, false);
        ecs_add_id(ecs_get_stage(world, 0), e, tag);
        ecs_readonly_end(world);
        zox_tst_check(event.heard == i + 1 && !ecs_has_id(world, e, tag), "event [%i], heard [%i] times, still on [%i]", i,
            event.heard, ecs_has_id(world, e, tag));
    }
    ecs_readonly_begin(world, false);
    ecs* stage = ecs_get_stage(world, 0);
    const entity together = ecs_new(stage);
    zox_tst_flecs_set(stage, together, value, 1);
    ecs_add_id(stage, together, tag);
    ecs_readonly_end(world);
    zox_tst_check(event.heard == 4 && !ecs_has_id(world, together, tag), "an event with its value in one merge, heard [%i] times",
        event.heard - 3);
    const entity hidden = ecs_new_w_id(world, EcsDisabled);
    ecs_add_id(world, hidden, kept);
    zox_tst_check(!enabled.heard && disabled.heard == 1, "a disabled entity was heard [%i] times, [%i] by one that asks for them",
        enabled.heard, disabled.heard);
    ecs_add_id(world, e, kept);
    ecs_add_id(world, e, kept);
    zox_tst_check(enabled.heard == 1 && disabled.heard == 2, "a tag that was on was heard again, [%i] times", enabled.heard);
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}

// tst: flecs_nf_queries, non fragmenting tags and links in queries, cached and not
//  - with one, without one, and all that link to a target (zox_each_linked)
//  - as it's added, and taken off again
static int zox_tst_flecs_count(ecs_query_t* query) {
    int count = 0;
    ecs_iter_t it = ecs_query_iter(query->world, query);
    while (ecs_query_next(&it)) {
        count += it.count;
    }
    return count;
}

void zox_tst_flecs_nf_queries_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity kind = ecs_new(world), hidden = ecs_new_w_id(world, EcsDontFragment), link = ecs_new_w_id(world, EcsDontFragment);
    const entity target = ecs_new(world), other = ecs_new(world);
    ecs_query_t* with[2];
    ecs_query_t* without[2];
    for (byte i = 0; i < 2; i++) {
        const ecs_query_cache_kind_t cache = i ? EcsQueryCacheAuto : EcsQueryCacheNone;
        with[i] = ecs_query(world, { .terms = {{ .id = kind }, { .id = hidden }}, .cache_kind = cache });
        without[i] = ecs_query(world, { .terms = {{ .id = kind }, { .id = hidden, .oper = EcsNot }}, .cache_kind = cache });
    }
    entity e[10];
    for (byte i = 0; i < 10; i++) {
        e[i] = ecs_new_w_id(world, kind);
        ecs_add_pair(world, e[i], link, i < 6 ? target : other);
    }
    for (byte step = 0; step < 3; step++) {
        const int marked = step == 0 ? 0 : step == 1 ? 3 : 2;
        if (step == 1) {
            ecs_add_id(world, e[0], hidden);
            ecs_add_id(world, e[4], hidden);
            ecs_add_id(world, e[9], hidden);
        } else if (step == 2) {
            ecs_remove_id(world, e[4], hidden);
        }
        for (byte i = 0; i < 2; i++) {
            const int has = zox_tst_flecs_count(with[i]), not = zox_tst_flecs_count(without[i]);
            zox_tst_check(has == marked && not == 10 - marked, "%s, [%i] with the tag and [%i] without, of [%i] marked in 10",
                i ? "cached" : "uncached", has, not, marked);
        }
    }
    ecs_delete(world, e[5]);
    int linked = 0;
    ecs_iter_t it = ecs_each_id(world, ecs_pair(link, target));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            linked += ecs_has_pair(world, it.entities[i], link, target);
        }
    }
    zox_tst_check(linked == 5, "[%i] entities link to the target, not 5", linked);
    for (byte i = 0; i < 2; i++) {
        ecs_query_fini(with[i]);
        ecs_query_fini(without[i]);
    }
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}

// tst: flecs_dead_name, a name queued for an entity that is deleted earlier in the same merge doesn't bring it back
//  - deleted itself, going with its parent, or spawned into a parent that dies in that merge (a stream system's chunks
//      as the game ends), the parent set before the name (nf_dying_grandparent names first)
//  - flecs patch "dead path" (doc/flecs/patches.md)
void zox_tst_flecs_dead_name_check(ecs* game_world) {
    (void) game_world;
    const char* cases[] = { "deleted itself", "gone with its parent", "a new ChildOf child", "a new non fragmenting child" };
    for (byte i = 0; i < 4; i++) {
        ecs* world = ecs_mini();
        const entity realm = ecs_new(world), terrain = ecs_new_w_pair(world, EcsChildOf, realm);
        const entity old = i ? ecs_new_w_pair(world, EcsChildOf, terrain) : ecs_new(world);
        ecs_readonly_begin(world, false);
        ecs* stage = ecs_get_stage(world, 0);
        ecs_delete(stage, i ? realm : old);
        const entity e = i < 2 ? old : ecs_new(stage);
        if (i == 2) {
            ecs_add_pair(stage, e, EcsChildOf, terrain);
        } else if (i == 3) {
            const EcsParent parent = { terrain };
            ecs_set_id(stage, e, ecs_id(EcsParent), sizeof(EcsParent), &parent);
        }
        ecs_set_name(stage, e, "late");
        ecs_readonly_end(world);
        zox_tst_check(!ecs_is_alive(world, e) && !ecs_lookup(world, "late"), "[%s] its name brought it back", cases[i]);
        zox_tst_check(!ecs_fini(world), "the world didn't end well");
    }
}

// tst: flecs_reused_target, a parent or link queued to an entity that dies earlier in the same merge isn't given to the
//  entity that takes its id in that merge
//  - as a stream system spawns chunks as the game ends: the realm's delete, then a prefab's instance into its terrain
//  - the instance's own children take the ids just freed, so its parent would be its child (flecs aborts, a release
//      build overflows the stack)
//  - flecs patch "reused target" (doc/flecs/patches.md)
void zox_tst_flecs_reused_target_check(ecs* game_world) {
    (void) game_world;
    for (byte linked = 0; linked < 2; linked++) {
        ecs* world = ecs_mini();
        const entity link = ecs_new(world);
        const entity realm = ecs_new(world), terrain = ecs_new_w_pair(world, EcsChildOf, realm);
        const entity prefab = ecs_new_w_id(world, EcsPrefab);
        for (byte i = 0; i < 3; i++) {
            ecs_add_id(world, ecs_new_w_pair(world, EcsChildOf, prefab), EcsPrefab);
        }
        // an instance with a used id, the ids after it taken: its children get freed ones
        const entity used = ecs_new(world);
        for (byte i = 0; i < 8; i++) {
            ecs_new(world);
        }
        ecs_delete(world, used);
        ecs_readonly_begin(world, false);
        ecs* stage = ecs_get_stage(world, 0);
        ecs_delete(stage, realm);
        const entity e = ecs_new_w_pair(stage, EcsIsA, prefab);
        ecs_add_pair(stage, e, linked ? link : EcsChildOf, terrain);
        ecs_readonly_end(world);
        zox_tst_check(ecs_is_alive(world, e) == linked, "[%s] the instance is alive [%i]", linked ? "link" : "parent", ecs_is_alive(world, e));
        zox_tst_check(!linked || !ecs_get_target(world, e, link, 0), "the link is to the entity that has its target's id now");
        zox_tst_check(!ecs_fini(world), "the world didn't end well");
    }
}

// tst: flecs_left_table, a child back in a table it left finds what its parent has now, not what it had then
//  - its parent has a child by Parent too: flecs told only the children it has of a change above, not the tables
//      they left, so a cached query read a component its parent no longer had (root_place3_system, a crash)
//  - flecs patch "empty child tables" (doc/flecs/patches.md)
void zox_tst_flecs_left_table_check(ecs* game_world) {
    (void) game_world;
    ecs* world = ecs_mini();
    const entity value = zox_tst_flecs_value(world), tag = ecs_new(world);
    ecs_query_t* query = ecs_query(world, {
        .cache_kind = EcsQueryCacheAuto,
        .terms = { { value, .src.id = EcsCascade, .trav = EcsChildOf }, { value, .src.id = EcsSelf } }
    });
    const entity parent = ecs_new_w_id(world, value);
    const entity child = ecs_new_w_pair(world, EcsChildOf, parent);
    ecs_add_id(world, child, value);
    ecs_set(world, ecs_new(world), EcsParent, { parent });
    zox_tst_check(ecs_query_count(query).entities == 1, "the child isn't found under its parent");
    ecs_add_id(world, child, tag);
    ecs_remove_id(world, parent, value);
    ecs_remove_id(world, child, tag);
    zox_tst_check(!ecs_query_count(query).entities, "the child still finds what its parent no longer has");
    ecs_add_id(world, parent, value);
    zox_tst_check(ecs_query_count(query).entities == 1, "the child doesn't find what its parent has again");
    ecs_query_fini(query);
    zox_tst_check(!ecs_fini(world), "the world didn't end well");
}

static void zox_tst_add_relied_on() {
    const struct { const char* name; void (*check)(ecs* world); } tests[] = {
        { "flecs_command_order", zox_tst_flecs_command_order_check },
        { "flecs_barrier", zox_tst_flecs_barrier_check },
        { "flecs_worker_rows", zox_tst_flecs_worker_rows_check },
        { "flecs_cascade_order", zox_tst_flecs_cascade_order_check },
        { "flecs_up_terms", zox_tst_flecs_up_terms_check },
        { "flecs_by_depth", zox_tst_flecs_by_depth_check },
        { "flecs_prefab_values", zox_tst_flecs_prefab_values_check },
        { "flecs_recycled_id", zox_tst_flecs_recycled_id_check },
        { "flecs_dead_name", zox_tst_flecs_dead_name_check },
        { "flecs_reused_target", zox_tst_flecs_reused_target_check },
        { "flecs_left_table", zox_tst_flecs_left_table_check },
        { "flecs_link_change", zox_tst_flecs_link_change_check },
        { "flecs_event_tag", zox_tst_flecs_event_tag_check },
        { "flecs_nf_queries", zox_tst_flecs_nf_queries_check },
    };
    for (byte i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        zox_tst_add(tests[i].name, zox_tst_assume_ready, tests[i].check, 30);
        zox_tst_set_setup(tests[i].name, NULL, 1);
    }
}
