// we should just add dirty hook to the settings entities
#include "settings.c"

static void lights_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        lights_settings_spawn(world, it->entities[i]);
    }
}

// --noemitters/--nolights: a launch entity's args set module globals before anything spawns
static void process_launch_lights(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "lights"), argv)) {
            process_arguments_lights(world, argv, 3);
        }
    }
}

void zox_events_lights(ecs* world) {
    zox_on_add(lights_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        lights_settings_observer_callback,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
    zox_on_add(process_launch_lights, [none] args.ArgInvoke);
}
