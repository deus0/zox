// its settings, spawned under the settings entity (Settings Initialize)
static void parts_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        setting_tags(world, spawn_setting_byte_slider(world, it->entities[i], "Character Res", character_res, character_res_limits), zox_id(SettingTabWorld), zox_id(SettingCharacterRes));
    }
}

// Character Res: bodies made after are as fine, and those there are follow (character_res.c)
static void parts_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SettingByte);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(SettingByte, value);
        character_res = value->value;
    }
}

// --character-res <n>: before its setting's there, which takes it
static void process_launch_parts(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "parts"), argv)) {
            const int res = argv[2] ? atoi(argv[2]) : 0;
            if (res >= character_res_limits.x && res <= character_res_limits.y) {
                character_res = res;
                zox_settings_set_by_args("Character Res");
            } else {
                zox_logw("--character-res expects %i to %i", character_res_limits.x, character_res_limits.y);
            }
        }
    }
}
