// FastStep given, changed or gone (sys/fast.c): the frame's length
static void time_fast_set_event(iter* it) {
    zox_sys_begin();
    zox_sys_in(FastStep);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(FastStep, step);
        zox_time_step = float_min(step->value, (float) max_zox_delta_time);
    }
}

static void time_fast_ended_event(iter* it) {
    (void) it;
    zox_time_step = 0;
}

void zox_events_timing(ecs* world) {
    zox_observer(time_fast_set_event, EcsOnSet, [in] timing.FastStep);
    zox_observer(time_fast_ended_event, EcsOnRemove, [none] timing.FastStep);
}
