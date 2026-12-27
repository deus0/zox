// the settings entity (Settings), 0 without one (a module's bare test)
entity get_settings(ecs* world) {
    entity settings = 0;
    zox_each_begin(Settings);
        settings = e;
    zox_each_end();
    return settings;
}

// its setting with a tag, 0 if none
entity find_setting(ecs* world, entity tag) {
    const entity settings = get_settings(world);
    return settings ? zox_get_child_by_id(world, settings, tag) : 0;
}
