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

// dark as its level's built, all that's under it there by now
static void level_lit_dark(ecs* world, entity level) {
    zox_each_child(world, level, zox_id(LevelLit), lit) {
        if (!zox_has(lit, LevelPowered)) {
            level_show(world, lit, 0);
        }
    }
}

static void level_built_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        level_portals_open(world, it->entities[i]);
        level_lit_dark(world, it->entities[i]);
    }
}

static void level_powered_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        level_portals_open(world, zox_get_parent(world, it->entities[i]));
    }
}

// what's drawn only with power, as it comes and goes
static void level_lit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        level_show(world, it->entities[i], it->event == EcsOnAdd);
    }
}

// shot: what it held is let go of, and it's back where it last got to
static void level_shot_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        zox_remove(e, LevelShot);
        if (!zox_has(e, LevelRest)) {
            continue;
        }
        body_let_go(world, e);
        zox_setv(e, Position3D, zox_getv(e, LevelRest));
        zox_setv(e, Velocity3D, float3_zero);
    }
}

static void zox_events_levels(ecs* world) {
    zox_on_add(level_built_event, [none] levels.LevelBuilt);
    zox_on_add(level_lit_event, [none] levels.LevelLit, [none] levels.LevelPowered);
    zox_observer(level_lit_event, EcsOnRemove, [none] levels.LevelLit, [none] levels.LevelPowered);
    zox_on_add(level_shot_event, [none] levels.LevelShot);
    zox_on_add(level_powered_event, [none] levels.LevelPair, [none] levels.LevelPowered);
}
