void light_volume_asked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_add(e, LightVolumeJob);
    }
}

// Studio Light switched: the models there are meshed again, their colours without the old light in them or with it
void studio_light_setting_event(iter* it) {
    zox_sys_world();
    zox_each_begin(LightVolumeGPULink);
        if (!zox_is_prefab(e) && zox_get(e, ColorRGBs)->length) {
            zox_add(e, VoxelNodeDirty);
        }
    zox_each_end();
}

static void zox_events_studio_lights(ecs* world) {
    zox_on_add(light_volume_asked_event, [none] rendering3.LightVolumeAsked);
    zox_on_add(studio_light_setting_event, [none] rendering3.SettingStudioLight, [none] core.Dirty);
}
