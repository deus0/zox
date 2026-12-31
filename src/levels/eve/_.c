// a level's own portals: the two of a pair lead to each other once neither's waiting for power, and stay so
static void level_portals_open(ecs* world, entity level) {
    entity_array_d* portals = zox_each_collect(world, zox_id(LevelPair));
    for (size_t i = 0; i < portals->size; i++) {
        const entity a = portals->data[i];
        for (size_t j = i + 1; j < portals->size; j++) {
            const entity b = portals->data[j];
            if (zox_get_parent(world, a) != level || zox_get_parent(world, b) != level || zox_getv(a, LevelPair) != zox_getv(b, LevelPair)) {
                continue;
            }
            const byte open = (!zox_has(a, LevelGated) || zox_has(a, LevelPowered)) && (!zox_has(b, LevelGated) || zox_has(b, LevelPowered));
            if (open) {
                portals_link(world, a, b);
            }
        }
    }
    dispose_entity_array_d(portals);
}

static void level_built_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        level_portals_open(world, it->entities[i]);
    }
}

static void level_powered_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        level_portals_open(world, zox_get_parent(world, it->entities[i]));
    }
}

static void zox_events_levels(ecs* world) {
    zox_on_add(level_built_event, [none] levels.LevelBuilt);
    zox_on_add(level_powered_event, [none] levels.LevelPair, [none] levels.LevelPowered);
}
