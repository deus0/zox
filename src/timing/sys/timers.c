// NOTE: Increments a timer with a state
//  - by the clock it follows (its ClockLink, its own ClockScale), stopped while that is, the frame's without one
void timer_system(iter* it) {
    byte dbg_log = 0;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerRate);
    zox_sys_out(TimerState);
    zox_sys_out(TimerTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerRate, rate);
        zox_sys_o(TimerState, state);
        zox_sys_o(TimerTime, timer);
        state->value = 0;
        if (timer->value == 0) {
            timer->value = rate->value;
        } else {
            timer->value -= clock_delta_of(world, e);
            if (timer->value <= 0) {
                timer->value = 0;
                state->value = 1;
                if (dbg_log) {
                    zox_log("Timer [%s] has Ticked", zox_sys_e_name);
                }
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(timer_system);