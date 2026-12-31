// a region starts generating (core Generating): its population map is work to do
void region_population_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GeneratePopulation));
}

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void npcs_settings_on_dirty(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingByte)) {
            byte value = zox_getv(e, SettingByte);
            if (zox_has(e, SettingNpcSpawn)) {
                character_spawn_rate_max = value + 1;
            } else if (zox_has(e, SettingNpcRange)) {
                character_spawn_distance = value;
            } else if (zox_has(e, SettingNoNpcs)) {
                disable_npcs = value;
            }
            if (dbg_log) {
                zox_log("Byte Setting [%s] Set [%i]", name->value, value);
            }
        }
    }
}

static void npcs_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        npcs_settings(world, it->entities[i]);
    }
}

void zox_events_characters3_terrain(ecs* world) {
    zox_on_add(region_population_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_on_add(npcs_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        npcs_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
