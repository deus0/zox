// tst: flecs_bulk_deferred, flecs_worker_create, flecs_bulk_observers, flecs_in_place_next (rules the engine stands on)
//  - flecs_bulk_deferred: ecs_bulk_init called by a system (writing to its stage, readonly world) isn't allowed
//      (doc/engine/spawning.md: bulk spawning runs from an immediate system or between frames)
//  - flecs_worker_create: a worker can't create entities (flecs asserts "cannot create entities in multithreaded mode"),
//      so a system on workers tags or queues and the main thread creates
//  - both ask a child process (fork): flecs aborts on the call, which can't be caught in the one running the test. If a
//      newer flecs allows it, the child ends without aborting and the test fails, to say the engine's rule can change
//  - flecs_bulk_observers: a bulk spawn's observers run once an entity, with its values already set
//  - flecs_in_place_next: a value written in place by a system is seen by the next system in the same phase, on every thread count
#ifndef zox_windows
#include <sys/resource.h>
#include <sys/wait.h>
#endif
#define zox_tst_rule_created 64
static ecs_entity_t zox_tst_rule_life = 0;

// flecs's own message of the call it aborts on goes to the parent through this pipe
static int zox_tst_rule_pipe[2];

static void zox_tst_rule_log(int32_t level, const char* file, int32_t line, const char* message) {
    (void) level; (void) file; (void) line;
    if (message) {
        const ssize_t written = write(zox_tst_rule_pipe[1], message, strlen(message));
        (void) written;
    }
}

// runs fn in a child process: its exit code (100 + how many entities it made), or minus the signal that ended it; what flecs
//  said before it ended goes to [said]
static int zox_tst_rule_child(int (*fn)(void), char* said, int said_size) {
    said[0] = 0;
#ifdef zox_windows
    (void) fn; (void) said_size;
    return -1000;     // no fork there: the rules are asked on the others
#else
    if (pipe(zox_tst_rule_pipe) != 0) {
        return -1000;
    }
    fflush(NULL);
    const pid_t pid = fork();
    if (pid == 0) {
        alarm(20);
        const struct rlimit no_core = { 0, 0 };     // an abort leaves no core file (they are big)
        setrlimit(RLIMIT_CORE, &no_core);
        close(zox_tst_rule_pipe[0]);
        ecs_os_api.log_ = zox_tst_rule_log;
        _exit(fn());
    }
    close(zox_tst_rule_pipe[1]);
    int status = 0;
    waitpid(pid, &status, 0);
    const ssize_t got = read(zox_tst_rule_pipe[0], said, said_size - 1);
    said[got > 0 ? got : 0] = 0;
    close(zox_tst_rule_pipe[0]);
    if (WIFSIGNALED(status)) {
        return -WTERMSIG(status);
    }
    return WEXITSTATUS(status);
#endif
}

static long zox_tst_rule_count(ecs_world_t* w, ecs_entity_t id) {
    long count = 0;
    ecs_query_desc_t desc = { 0 };
    desc.terms[0].id = id;
    ecs_query_t* query = ecs_query_init(w, &desc);
    ecs_iter_t it = ecs_query_iter(w, query);
    while (ecs_query_next(&it)) {
        count += it.count;
    }
    ecs_query_fini(query);
    return count;
}

static void zox_tst_rule_bulk_system(ecs_iter_t* it) {
    ecs_bulk_desc_t desc = { .count = 3 };
    desc.ids[0] = zox_tst_rule_life;
    ecs_bulk_init(it->world, &desc);
}

// ecs_bulk_init from a system: how many entities exist after
static int zox_tst_rule_bulk_in_system(void) {
    ecs_world_t* w = ecs_init();
    zox_tst_rule_life = zox_tst_ways_component(w, sizeof(float), 4);
    const ecs_entity_t trigger = ecs_new(w);
    ecs_add_id(w, ecs_new(w), trigger);
    ecs_system_desc_t system = { 0 };
    system.entity = ecs_new(w);
    ecs_add_pair(w, system.entity, EcsDependsOn, EcsOnUpdate);
    system.query.terms[0].id = trigger;
    system.callback = zox_tst_rule_bulk_system;
    ecs_system_init(w, &system);
    ecs_progress(w, 0);
    const long made = zox_tst_rule_count(w, zox_tst_rule_life);
    ecs_fini(w);
    return 100 + (int) made;
}

static void zox_tst_rule_create_system(ecs_iter_t* it) {
    for (int i = 0; i < it->count; i++) {
        ecs_new(it->world);
    }
}

// ecs_new from rows on 4 workers: how many entities exist after
static int zox_tst_rule_create_on_workers(void) {
    ecs_world_t* w = ecs_init();
    const ecs_entity_t trigger = ecs_new(w);
    for (int i = 0; i < zox_tst_rule_created; i++) {
        ecs_add_id(w, ecs_new(w), trigger);
    }
    ecs_set_threads(w, 4);
    ecs_system_desc_t system = { 0 };
    system.entity = ecs_new(w);
    ecs_add_pair(w, system.entity, EcsDependsOn, EcsOnUpdate);
    system.query.terms[0].id = trigger;
    system.callback = zox_tst_rule_create_system;
    system.multi_threaded = true;
    ecs_system_init(w, &system);
    const long before = ecs_count_id(w, EcsAny);
    ecs_progress(w, 0);
    const long made = ecs_count_id(w, EcsAny) - before;
    ecs_fini(w);
    return 100 + (int) (made < 99 ? made : 99);
}

byte zox_tst_rules_ready(ecs* world) {
    (void) world;
    return 1;
}

// flecs aborts on a call it doesn't allow: a flecs with its asserts off (a release build) can't be asked, nor windows (no fork)
static int zox_tst_rule_asserts_on(void) {
#if defined(zox_windows) || (defined(FLECS_NDEBUG) && !defined(FLECS_KEEP_ASSERT))
    return 0;
#else
    return 1;
#endif
}

// the child must end aborted (signal 6) with flecs's words about it: [words] is in what it said
static void zox_tst_rule_check_aborted(const char* name, int (*fn)(void), const char* words) {
    if (!zox_tst_rule_asserts_on()) {
        zox_log("[tst] %s skipped: this build has flecs's asserts off, there is nothing to ask", name);
        return;
    }
    char said[1024];
    const int result = zox_tst_rule_child(fn, said, sizeof(said));
    zox_log("[tst] [metric] %s the child ended with [%i] (below 0 the signal, else 100 + entities made), flecs said [%.200s]", name, result, said);
    zox_tst_check(result == -SIGABRT, "%s: the child ended with [%i], not aborted: flecs now allows it?", name, result);
    zox_tst_check(strstr(said, words) != NULL, "%s: flecs aborted but not for [%s]", name, words);
}

void zox_tst_bulk_deferred_check(ecs* world) {
    (void) world;
    zox_tst_rule_check_aborted("flecs_bulk_deferred", zox_tst_rule_bulk_in_system, "readonly");
}

void zox_tst_worker_create_check(ecs* world) {
    (void) world;
    zox_tst_rule_check_aborted("flecs_worker_create", zox_tst_rule_create_on_workers, "multithreaded");
}

// flecs_bulk_observers: a bulk spawn's observers hear each entity once, with its values already in
#define zox_tst_rule_bulk 50
static int zox_tst_rule_heard_add[zox_tst_rule_bulk + 1];
static int zox_tst_rule_heard_set[zox_tst_rule_bulk + 1];
static int zox_tst_rule_heard_wrong;          // heard another entity
static int zox_tst_rule_value_missing[2];      // heard before its value was in, by the OnAdd and the OnSet observer
static int zox_tst_rule_heard_calls;
static ecs_entity_t zox_tst_rule_first;

static void zox_tst_rule_hear(ecs_iter_t* it, int* heard, int* missing) {
    zox_tst_rule_heard_calls++;
    for (int i = 0; i < it->count; i++) {
        const long index = (long) (it->entities[i] - zox_tst_rule_first);
        if (index < 0 || index >= zox_tst_rule_bulk) {
            zox_tst_rule_heard_wrong++;
            continue;
        }
        heard[index]++;
        // the bulk's data is the index plus 1
        const float* life = ecs_get_id(it->world, it->entities[i], zox_tst_rule_life);
        *missing += !life || *life != (float) (index + 1);
    }
}

static void zox_tst_rule_hear_add(ecs_iter_t* it) {
    zox_tst_rule_hear(it, zox_tst_rule_heard_add, &zox_tst_rule_value_missing[0]);
}

static void zox_tst_rule_hear_set(ecs_iter_t* it) {
    zox_tst_rule_hear(it, zox_tst_rule_heard_set, &zox_tst_rule_value_missing[1]);
}

static ecs_entity_t zox_tst_rule_observer(ecs_world_t* w, ecs_entity_t event, ecs_id_t id, ecs_iter_action_t callback) {
    ecs_observer_desc_t desc = { 0 };
    desc.query.terms[0].id = id;
    desc.events[0] = event;
    desc.callback = callback;
    return ecs_observer_init(w, &desc);
}

void zox_tst_bulk_observers_check(ecs* world) {
    (void) world;
    ecs_world_t* w = ecs_init();
    zox_tst_rule_life = zox_tst_ways_component(w, sizeof(float), 4);
    const ecs_entity_t tag = ecs_new(w);
    zox_tst_rule_observer(w, EcsOnAdd, tag, zox_tst_rule_hear_add);
    zox_tst_rule_observer(w, EcsOnSet, zox_tst_rule_life, zox_tst_rule_hear_set);
    // the entities' ids follow the one before the spawn
    zox_tst_rule_first = ecs_new(w) + 1;
    float lives[zox_tst_rule_bulk];
    for (int i = 0; i < zox_tst_rule_bulk; i++) {
        lives[i] = (float) (i + 1);
    }
    void* data[] = { NULL, lives };
    ecs_bulk_desc_t desc = { .count = zox_tst_rule_bulk, .data = data };
    desc.ids[0] = tag;
    desc.ids[1] = zox_tst_rule_life;
    const ecs_entity_t* made = ecs_bulk_init(w, &desc);
    zox_tst_check(made[0] == zox_tst_rule_first, "the bulk's first entity [%lu] is not the id after the one before [%lu]",
        (unsigned long) made[0], (unsigned long) zox_tst_rule_first);
    int add_wrong = 0, set_wrong = 0;
    for (int i = 0; i < zox_tst_rule_bulk; i++) {
        add_wrong += zox_tst_rule_heard_add[i] != 1;
        set_wrong += zox_tst_rule_heard_set[i] != 1;
    }
    zox_log("[tst] [metric] flecs_bulk_observers [%i] entities heard in [%i] calls", zox_tst_rule_bulk, zox_tst_rule_heard_calls);
    zox_tst_check(add_wrong == 0, "[%i] of [%i] entities not heard exactly once by the OnAdd observer", add_wrong, zox_tst_rule_bulk);
    zox_tst_check(set_wrong == 0, "[%i] of [%i] entities not heard exactly once by the OnSet observer", set_wrong, zox_tst_rule_bulk);
    zox_log("[tst] [metric] flecs_bulk_observers values not in yet when heard: OnAdd [%i], OnSet [%i]", zox_tst_rule_value_missing[0], zox_tst_rule_value_missing[1]);
    zox_tst_check(zox_tst_rule_heard_wrong == 0, "[%i] heard that weren't the bulk's", zox_tst_rule_heard_wrong);
    zox_tst_check(zox_tst_rule_value_missing[1] == 0, "[%i] heard by OnSet before their value was in", zox_tst_rule_value_missing[1]);
    ecs_fini(w);
}

// flecs_in_place_next: system A writes lives in place (a field), system B after it in the same phase reads them, each frame's
//  value; on one thread and on 4 (both systems on the workers)
#define zox_tst_rule_rows 1000
static int zox_tst_rule_frame;
static int zox_tst_rule_seen_wrong;

static void zox_tst_rule_write(ecs_iter_t* it) {
    float* lives = ecs_field_w_size(it, sizeof(float), 0);
    for (int i = 0; i < it->count; i++) {
        lives[i] = (float) zox_tst_rule_frame;
    }
}

static void zox_tst_rule_read(ecs_iter_t* it) {
    const float* lives = ecs_field_w_size(it, sizeof(float), 0);
    int wrong = 0;
    for (int i = 0; i < it->count; i++) {
        wrong += lives[i] != (float) zox_tst_rule_frame;
    }
    __atomic_add_fetch(&zox_tst_rule_seen_wrong, wrong, __ATOMIC_RELAXED);
}

static int zox_tst_rule_in_place(int threads) {
    ecs_world_t* w = ecs_init();
    zox_tst_rule_life = zox_tst_ways_component(w, sizeof(float), 4);
    static float zero[zox_tst_rule_rows];
    void* data[] = { zero };
    ecs_bulk_desc_t desc = { .count = zox_tst_rule_rows, .data = data };
    desc.ids[0] = zox_tst_rule_life;
    ecs_bulk_init(w, &desc);
    if (threads > 1) {
        ecs_set_threads(w, threads);
    }
    for (int s = 0; s < 2; s++) {
        ecs_system_desc_t system = { 0 };
        system.entity = ecs_new(w);
        ecs_add_pair(w, system.entity, EcsDependsOn, EcsOnUpdate);
        system.query.terms[0].id = zox_tst_rule_life;
        system.callback = s ? zox_tst_rule_read : zox_tst_rule_write;
        system.multi_threaded = threads > 1;
        ecs_system_init(w, &system);
    }
    zox_tst_rule_seen_wrong = 0;
    for (zox_tst_rule_frame = 1; zox_tst_rule_frame <= 10; zox_tst_rule_frame++) {
        ecs_progress(w, 0);
    }
    ecs_fini(w);
    return zox_tst_rule_seen_wrong;
}

void zox_tst_in_place_next_check(ecs* world) {
    (void) world;
    const int one = zox_tst_rule_in_place(1);
    const int four = zox_tst_rule_in_place(4);
    zox_tst_check(one == 0, "on one thread the next system read [%i] rows that weren't what the one before wrote in place", one);
    zox_tst_check(four == 0, "on 4 threads the next system read [%i] rows that weren't what the one before wrote in place", four);
}
