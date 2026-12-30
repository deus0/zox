#include "boot.c"
#include "settings.c"

void zox_apps_events(ecs* world) {
    zox_on_add(app_unseen_event, [none] apps.GpuDispose);
    zox_on_add(app_seen_event, [none] apps.GpuRestore);
    zox_on_add(app_keeps_time_event, [none] timing.KeepsTime);
    zox_observer(app_stops_time_event, EcsOnRemove, [none] timing.KeepsTime);
    zox_on_add(
        zox_settings_apps,
        [none] settings.Settings,
        [none] core.Initialize,
    );
    zox_on_add(
        zox_apps_boot,
        [none] apps.App,
        [none] core.Initialize,
    );
    zox_on_add(
        zox_settings_dirty_apps,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
