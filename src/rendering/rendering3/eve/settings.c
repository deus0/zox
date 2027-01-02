void rendering3_settings_spawn(ecs* world, entity settings) {
    setting_tags(world, spawn_setting_byte(world, settings, "Grass Animation", zox_grass_animation), zox_id(SettingTabVideo), zox_id(SettingGrassAnimation));
    setting_tags(world, spawn_setting_byte(world, settings, "Studio Light", zox_studio_light), zox_id(SettingTabVideo), zox_id(SettingStudioLight));
    setting_tags(world, spawn_setting_byte(world, settings, "Studio Shadows", zox_studio_shadows), zox_id(SettingTabVideo), zox_id(SettingStudioShadows));
}

void rendering3_settings_observer_callback(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (!zox_has(e, SettingByte)) {
            continue;
        }
        byte value = zox_getv(e, SettingByte);
        if (dbg_log) {
            zox_log("Setting [rendering3] [byte] [%s] [%i]",
                name->value,
                value);
        }
        if (zox_has(e, SettingGrassAnimation)) {
            zox_grass_animation = value;
        } else if (zox_has(e, SettingStudioLight)) {
            studio_light_set(world, value);
        } else if (zox_has(e, SettingStudioShadows)) {
            zox_studio_shadows = value;
        }
    }
}
