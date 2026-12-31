static void process_launch_rendering(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "rendering"), argv)) {
            process_arguments_rendering(world, argv, 3);
        }
    }
}

static void gpu_dispose_rendering_event(iter* it) {
    zox_sys_world();
    gpu_dispose_rendering(world);
}

static void gpu_restore_rendering_event(iter* it) {
    zox_sys_world();
    gpu_restore_rendering(world);
    for (int i = 0; i < it->count; i++) {
        zox_add(it->entities[i], RenderingRestored);
        zox_remove(it->entities[i], RenderingRestored);
    }
}

static void rendering_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        rendering_settings(world, it->entities[i]);
    }
}

void zox_events_rendering(ecs* world) {
    zox_on_add(gpu_dispose_rendering_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_rendering_event, [none] apps.GpuRestore);
    zox_on_add(process_launch_rendering, [none] args.ArgInvoke);
    zox_observer(instance_depth_event, EcsOnSet, [in] rendering.RenderDepth);
    // its settings: spawned under the settings entity, applied when one changes
    zox_on_add(rendering_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        rendering_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}