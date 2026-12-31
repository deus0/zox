// its settings, spawned under the settings entity (Settings Initialize)
void npcs_settings(ecs* world, entity e) {
    setting_tags(world, spawn_setting_byte_slider(world, e, "Npc Spawn", character_spawn_rate_max ? character_spawn_rate_max - 1 : 0, character_spawn_rate_limits), zox_id(SettingTabWorld), zox_id(SettingNpcSpawn));
    setting_tags(world, spawn_setting_byte_slider(world, e, "Npc Range", character_spawn_distance, character_spawn_distance_limits), zox_id(SettingTabWorld), zox_id(SettingNpcRange));
#ifdef zox_debug_settings
    setting_tags(world, spawn_setting_byte(world, e, "No Npcs", disable_npcs), zox_id(SettingTabDebug), zox_id(SettingNoNpcs));
    // spawn_setting_byte(world, e, "Smooth Lighting", zox_smooth_lighting);
#endif
}
