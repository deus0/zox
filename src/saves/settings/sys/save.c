// Grab all the settings and add to a single user file
void setting_save_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    // changed ones (Update, the frame after their Dirty): one write for all of them
    const entity settings = it->count ? zox_get_parent(world, it->entities[0]) : 0;
    if (!settings) {
        return;
    }
    const char* app_name = settings_game_name;
    const char* filepath = get_settings_file(app_name);
    FILE* file = zox_file_begin(filepath);
    if (!file) {
        zox_loge("failed to open settings file [%s]: %s", filepath, strerror(errno));
        return;
    }
    if (dbg_log) zox_log("Saving Settings [%s]: %i ", filepath, it->count);
    iter it2 = zox_children(world, settings);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity e = it2.entities[j];
            if (!zox_has(e, Setting)) {
                continue;
            }
            const ZoxName* name = zox_get(e, ZoxName);
            if (zox_has(e, SettingByte)) {
                byte value = zox_getv(e, SettingByte);
                fprintf(file, "%s:byte:%u\n", name->value, value);
                if (dbg_log) {
                    zox_log("   - Saved Byte [%s] %i", name->value, value);
                }
            } else if (zox_has(e, SettingInt)) {
                int value = zox_getv(e, SettingInt);
                fprintf(file, "%s:int:%d\n", name->value, value);
                if (dbg_log) {
                    zox_log("   - Saved Int [%s] [%i]", name->value, value);
                }
            } else if (zox_has(e, SettingFloat)) {
                float value = zox_getv(e, SettingFloat);
                fprintf(file, "%s:float:%.9g\n", name->value, value);
                if (dbg_log) {
                    zox_log("   - Saved Float [%s] [%f]", name->value, value);
                }
            }
        }
        //  fprintf(f, "%s:string:%s\n",s.name, s.value_string);
    }
    zox_file_end(file, filepath);
    zox_sys_on_end();
} zoxd_system(setting_save_system);
