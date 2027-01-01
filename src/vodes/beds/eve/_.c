void zox_events_beds(ecs* world) {
    zox_on_add(on_sleeping, [none] characters.Sleeping);
    zox_on_add(on_waking, [none] beds.Waking);
    zox_on_add(on_sleeper_died, [none] core.Dead, [none] characters.Sleeping);
}