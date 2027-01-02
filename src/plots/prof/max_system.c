entity max_system;

// NOTE: From Module, go through all systems and find biggest
void max_system_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    // entity max_system = 0;
    double max_delta = 0;
    zox_sys_begin();
    zox_sys_in(DoubleDataMax);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DoubleDataMax, max);
        if (max->value > max_delta) {
            max_delta = max->value;
            max_system = e;
        }
    }
    if (max_system && dbg_log) {
        zox_log("Biggest System Time [%s]:[%f]",
            zox_getn(max_system),
            max_delta);
    }
    zox_sys_on_end();
} zoxd_system(max_system_system);
