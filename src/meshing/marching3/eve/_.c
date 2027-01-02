#include "settings.c"

static void zox_events_marching3(ecs* world) {
    zox_on_add(marching_launch_event, [none] args.ArgInvoke);
    zox_on_add(marching_settings_event, [none] meshing3.SettingGpuMeshing);
    zox_on_add(marching_setting_event, [in] settings.SettingByte, [none] marching3.SettingMarchingModels, [none] core.Dirty);
}
