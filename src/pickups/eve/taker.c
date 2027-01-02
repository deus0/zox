// A pickup has who takes it (PickupTaker): it's a body no more, flies to them, and is theirs as it gets there (pickup_ending)
//  - at the merge, on the main thread: its wait is an entity of its own, which a worker can't make
void pickup_taker_event(iter* it) {
    zox_sys_world();
    const entity taker = zox_pair_second(world, it->event_id);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_valid(taker)) {    // gone since: anyone's again
            zox_setv(e, PickedUp, pickup_state_none);
            zox_setv(e, CollisionDisabled, 0);
            continue;
        }
        pickup_body_stop(world, e);
        lerp_to_entity(world, e, taker, 0.1f, 0.6f);
        delay_event2(world, pickup_ending, taker, e, 0.6f);
    }
}
