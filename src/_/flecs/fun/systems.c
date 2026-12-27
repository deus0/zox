int zox_debug_print_systems(ecs *world) {
    int checker = zox_count_ids(EcsSystem);
    zox_log("+🛠️   Systems [%i] (query:%i)", zox_statistics_systems, checker)
    return zox_statistics_systems;
}

int zox_debug_print_components() {
    zox_log("+🛠️   Components [%i]", zox_statistics_components)
    return zox_statistics_components;
}

int zox_debug_print_modules() {
    zox_log("+🛠️   Modules [%i]", zox_statistics_modules)
    return zox_statistics_modules;
}
// whether a system's query takes an entity: a draw that skips a hidden mesh doesn't (tst chunk_cull)
byte zox_system_matches(ecs* world, entity system, entity e) {
    const ecs_system_t* s = ecs_system_get(world, system);
    if (!s || !s->query) {
        return 0;
    }
    ecs_iter_t it;
    const byte matches = ecs_query_has(s->query, e, &it);
    if (matches) {
        ecs_iter_fini(&it);
    }
    return matches;
}

// a system's time this frame in seconds, every worker's summed (flecs begins them again each frame it measures)
static inline double zox_system_seconds(const ecs_system_t* system) {
    const ecs_ftime_t* times = ecs_vec_first_t(&system->time_spent, ecs_ftime_t);
    double seconds = 0;
    for (int i = 0; i < ecs_vec_count(&system->time_spent); i++) {
        seconds += times[i];
    }
    return seconds;
}
