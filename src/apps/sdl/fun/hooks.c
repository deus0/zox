void sdl_on_window_moved(ecs *world, entity e, int2 position) {
    zox_logv("> sdl_on_window_moved [%ix%i]", position.x, position.y);
    zox_set(e, WindowPosition, { position });
    if (!zox_getv(e, WindowFullscreen) && !zox_getv(e, WindowMaximized)) {
        zox_set(e, WindowPositionRestore, { position });
        zox_logv("+ setting window restore position to [%ix%i]", position.x, position.y);
    }
    byte old_monitor_index = zox_getv(e, WindowMonitor);
    byte monitor_index = zox_app_get_monitor(world, e);
    if (old_monitor_index != monitor_index) {
        zox_set(e, WindowMonitor, { monitor_index });
        zox_log("TODO: Set monitor setting here");
        if (is_log_monitors) {
            zox_log("+ window moved to monitor [%i]", monitor_index);
        }
    }
}

void on_window_resized(ecs *world, entity e, int2 size, byte dbg_log) {
    // Cache the size before we resize
    byte fullscreen = zox_getv(e, WindowFullscreen);
    if (!fullscreen && !zox_getv(e, WindowMaximized)) {
        zox_set(e, WindowSizeRestore, { size });
        // zox_log("WindowSizeRestore Set [%ix%i]", size.x, size.y);
    }
    // Only work if resizing our entity
    if (int2_equals(size, zox_getv(e, WindowSize))) {
        return;
    }
    // resize
    zox_set(e, WindowSize, { size });
    zox_add(e, WindowSizeDirty);
#ifdef zox_vulkan
    vulkan_resize(size);
#endif
    if (dbg_log) {
        zox_logv("+ WindowSizeDirty [%ix%i]", size.x, size.y);
    }
}
