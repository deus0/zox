// The program run faster, a long walk or a wait: longer steps, one after another. Every clock, skill and cooldown goes by the
//  frame's time, so all of it speeds up together
//  - till its time's up, or time_fast_end by whoever saw something worth stopping for: the next frame is a usual one
//  - FastStep's removal is the event that it ended, for whoever began it
//  - a step's max_zox_delta_time at most: past it clocks run on and nothing moves further

void time_fast_begin(ecs* world, entity e, float step, double seconds) {
    zox_setv(e, FastLeft, seconds);
    zox_setv(e, FastStep, step);
}

void time_fast_end(ecs* world, entity e) {
    zox_remove(e, FastStep);
    zox_remove(e, FastLeft);
}

void time_fast_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(FastLeft);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(FastLeft, left);
        left->value -= zox_delta_time;
        if (left->value <= 0) {
            time_fast_end(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(time_fast_system);
