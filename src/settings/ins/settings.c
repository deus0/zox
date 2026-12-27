void spawn_toggle_setting_arg(ecs* world, entity manager) {
    const entity arg = spawn_arg(world, manager, "toggle");
    zox_add(arg, ToggleSetting);
    set_ArgUsage(world, arg, "/toggle <setting>");
}

// the settings of a program, read from the file of its name: manager is whose terminal sets them (/set, /toggle)
entity spawn_settings(ecs* world, entity manager, const char* name) {
    zox_instance(prefab_settings);
    zox_name("settings");
    set_ZoxName(world, e, name);
    zox_link(world, e, ArgManagerLink, manager);
    spawn_toggle_setting_arg(world, manager);
    return e;
}
