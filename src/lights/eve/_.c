// we should just add dirty hook to the settings entities
#include "settings.c"

static void lights_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        lights_settings_spawn(world, it->entities[i]);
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
}
