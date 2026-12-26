// A module to load again: its builds are this source changed (library.c), the line that says step
#include "step.c"
zoxc_int(ProbeCount);           // added to by the system
zoxc_int(ProbeSeen);            // by the observer, what is static in this file
zoxc_int(ProbeHook);            // a constructor's
zoxc_function(ProbeHeld, int, void);    // a function an entity holds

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

zox_ctor(ProbeHook, ptr, { ptr->value = probe_step; })
zox_dtor(ProbeHook, ptr, { })
zox_copy(ProbeHook, dst, src, { dst->value = src->value; })
zox_move(ProbeHook, dst, src, { dst->value = src->value; })

void import_reload_probe(ecs* world) {
    zox_module(reload_probe);
    zoxd_int(ProbeCount);
    zoxd_int(ProbeSeen);
    zoxd(ProbeHeld);
    zoxd_int(ProbeHook);
    zox_define_hooks(ProbeHook);
    zox_system(probe_count_system, zoxp_update, [out] reload_probe.ProbeCount);
    zox_on_add(probe_dirty_event, [out] reload_probe.ProbeSeen, [none] core.Dirty);
}
