// a brain begins to learn: it and all it has are given what it takes (sys/listeners.c)
static void brain_learns_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        const ordered_children all = zox_get_ordered_children(world, e);
        zox_add(e, FindListeners);
        for (int j = 0; j < all.length; j++) {
            zox_add(all.value[j], FindListeners);
        }
    }
}

void zox_events_neurals(ecs* world) {
    zox_on_add(brain_learns_event, [none] neurals.NeuronRate, [none] neurals.Brain);
}
