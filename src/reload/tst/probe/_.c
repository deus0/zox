// A module to load again: its builds are this source changed (library.c), the line that says step
#include "step.c"
zoxc_int(ProbeCount);           // added to by the system
zoxc_int(ProbeSeen);            // by the observer, what is static in this file
zoxc_int(ProbeHook);            // a constructor's
zoxc_function(ProbeHeld, int, void);    // a function an entity holds

zoxc_int(ProbeOld);             // by what only the first build registers
zoxc_int(ProbeNew);             // by what only those after do
zoxc_int(ProbeQuery);           // by the system whose query is another in those

static int probe_frames = 1;    // the system's so far, it goes on

int probe_frames_so_far(void) {
    return probe_frames;
}

static int probe_static_step(void) {
    return probe_step;
}

int probe_held(void) {
    return probe_step * 100;
}

entity spawn_prefab_probe(ecs* world) {
    zox_prefab();
    zox_setv(e, IntValue, probe_step);
    return e;
}

static void probe_count_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(ProbeCount);
    probe_frames++;
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ProbeCount, count);
        count->value += probe_add;
    }
    zox_sys_on_end();
} zoxd_system(probe_count_system);

static void probe_dirty_event(iter* it) {
    zox_sys_begin();
    zox_sys_out(ProbeSeen);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ProbeSeen, seen);
        seen->value += probe_static_step();
    }
}

static void probe_add_to(iter* it) {
    zox_sys_begin();
    zox_sys_out(IntValue);          // whichever int is the first of the query
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(IntValue, count);
        count->value++;
    }
}

#if probe_step == 1
static void probe_old_system(iter* it) {
    zox_sys_on_begin();
    probe_add_to(it);
    zox_sys_on_end();
} zoxd_system(probe_old_system);

static void probe_old_event(iter* it) {
    probe_add_to(it);
}
#else
static void probe_new_system(iter* it) {
    zox_sys_on_begin();
    probe_add_to(it);
    zox_sys_on_end();
} zoxd_system(probe_new_system);

static void probe_new_event(iter* it) {
    probe_add_to(it);
}
#endif

static void probe_query_system(iter* it) {
    zox_sys_on_begin();
    probe_add_to(it);
    zox_sys_on_end();
} zoxd_system(probe_query_system);

#ifdef zox_tests
static byte probe_tst_ready(ecs* world) {
    (void) world;
    return 1;
}

static void probe_tst_check(ecs* world) {
    (void) world;
    zox_tst_check(probe_step, "no step");
}
#endif

zox_ctor(ProbeHook, ptr, { ptr->value = probe_step; })
zox_dtor(ProbeHook, ptr, { })
zox_copy(ProbeHook, dst, src, { dst->value = src->value; })
zox_move(ProbeHook, dst, src, { dst->value = src->value; })

void import_reload_probe(ecs* world) {
    zox_module(reload_probe);
    zoxd_int(ProbeCount);
    zoxd_int(ProbeSeen);
    zoxd_int(ProbeOld);
    zoxd_int(ProbeNew);
    zoxd_int(ProbeQuery);
    zoxd(ProbeHeld);
    zoxd_int(ProbeHook);
    zox_define_hooks(ProbeHook);
    zox_system(probe_count_system, zoxp_update, [out] reload_probe.ProbeCount);
    zox_on_add(probe_dirty_event, [out] reload_probe.ProbeSeen, [none] core.Dirty);
    // a query, a system, an observer and tests that are others after the first build
#if probe_step == 1
    zox_system(probe_old_system, zoxp_update, [out] reload_probe.ProbeOld);
    zox_system(probe_query_system, zoxp_update, [out] reload_probe.ProbeQuery, [none] reload_probe.ProbeHook);
    zox_on_add(probe_old_event, [out] reload_probe.ProbeOld, [none] core.Dirty);
#else
    zox_system(probe_new_system, zoxp_update, [out] reload_probe.ProbeNew);
    zox_system(probe_query_system, zoxp_update, [out] reload_probe.ProbeQuery);
    zox_on_add(probe_new_event, [out] reload_probe.ProbeNew, [none] core.Dirty);
#endif
#ifdef zox_tests
    zox_tst_add("library_probe_kept", probe_tst_ready, probe_tst_check, probe_step);
#if probe_step == 1
    zox_tst_add("library_probe_old", probe_tst_ready, probe_tst_check, 1);
#else
    zox_tst_add("library_probe_new", probe_tst_ready, probe_tst_check, 1);
#endif
#endif
}
