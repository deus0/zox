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

// --studio-light, --nostudiolight, --studio-shadows: as their settings do, its shaders asked for too (these are read after the others are made)
static void studio_launch_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "rendering3"), argv)) {
            continue;
        }
        const byte on = !strcmp(argv[1], "--studio-light");
        if (on || !strcmp(argv[1], "--nostudiolight")) {
            studio_light_set(world, on);
            zox_settings_set_by_args("Studio Light");
        } else {
            zox_studio_shadows = 1;
            zox_settings_set_by_args("Studio Shadows");
        }
    }
}
