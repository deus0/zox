// a call's time counted down, and said when it's up (EventDue): what's called may create, so it's called at the merge
void timed_event_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(EventTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(EventTime, time);
        time->value -= zox_delta_time;
        if (time->value <= 0) {
            zox_add(e, EventDue);
        }
    }
    zox_sys_on_end();
} zoxd_system(timed_event_system);
