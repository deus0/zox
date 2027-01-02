void zox_systems_prof(ecs* world) {
    // the plots read it after zoxp_update's barrier (plots/sys)
    zox_system(
        frame_samples_system,
        zoxp_update,
        [out] plots.DoubleData,
        [none] plots.FrameSamples
    );
    zox_system(
        fps_curve_system,
        zoxp_update,
        0
    );
    // a curve's max
    zox_system(
        max_data_system,
        zoxp_update,
        [in] plots.DoubleData,
        [out] plots.DoubleDataMax,
    );
#ifdef zox_time_systems
    // the two below stay on the main thread: they are built only with zox_time_systems and no test builds it, so a move would be unproved
    // a system's SystemDeltaCache onto its curve
    zox_system_1(
        system_time_add_system,
        zoxp_dbg_begin,
        [in] core.SystemDeltaCache,
        [out] plots.DoubleData
    );
    // logs a SystemDeltaCache too high
    zox_system_1(
        system_delta_log_system,
        zoxp_dbg_begin,
        [in] core.SystemDeltaCache
    );
    // the highest DoubleDataMax of all systems
    zox_system(
        max_system_system,
        zoxp_update,
        [in] plots.DoubleDataMax,
        [none] core.ZoxSystem
    );
#endif
}