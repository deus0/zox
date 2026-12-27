entity spawn_prefab_settings(ecs* world) {
    zox_prefab();
    zox_prefab_name("settings");
    zox_add(e, Settings);
    zox_set(e, ZoxName, { 0 });
    zox_setv(e, LoadSettings, zox_load_settings_start);
    zox_add(e, PreInitialize);
    return e;
}
