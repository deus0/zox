#include "taker.c"

// PickupTaken lasts until the merge its observers run at
void pickup_taken_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], PickupTaken);
    }
}

void zox_events_pickups(ecs* world) {
    zox_on_add(pickup_taken_event, [none] pickups.PickupTaken);
    zox_on_add(pickup_taker_event, [none] pickups.Pickup, [none] (pickups.PickupTaker, *));
}
