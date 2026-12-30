static void pickup_give_item(ecs* world, entity user, entity pickup) {
    // If bugged
    entity base_item = zox_get_link(world, pickup, ItemLink);
    if (!zox_valid(base_item)) {
        zox_loge("Pickup item is invalid");
        zox_delete(pickup);
        return;
    }
    byte quantity = zox_has(pickup, Quantity) ?
        zox_getv(pickup, Quantity) : 1;
    if (give_item(world, user, base_item, quantity)) {
        char format[32] = "You got %s";
        if (quantity > 1) {
            snprintf(format, sizeof(format), "You got %i %%s", quantity);
        }
        game_log_add_name(world, user, zox_id(GameLogItem), format, base_item);
        // its link first, so what observes PickupTaken reads the item
        zox_set_link(world, user, PickupItemLink, base_item);
        zox_add(user, PickupTaken);
        zox_delete(pickup);
        return;
    }
    // reset
    zox_logw("Item failed to add to user [%s]",
        zox_getn(base_item));
    zox_setv(pickup, PickedUp, 0);
    zox_setv(pickup, CollisionDisabled, 0);
}

// what flew to its picker is its: experience, or an item for its slots (pickup_give_item)
void pickup_ending(
    ecs* world,
    entity user,
    entity pickup)
{
    // it or who picked it up gone while it flew to them (its delayed event: a game ended)
    if (!zox_valid(pickup)) {
        return;
    }
    if (!zox_valid(user)) {
        zox_delete(pickup);
        return;
    }
    if (zox_has(pickup, ExperienceValue)) {
        experience_add(world, user, zox_getv(pickup, ExperienceValue), 0);
        zox_delete(pickup);
        return;
    }
    pickup_give_item(world, user, pickup);
}

// PickupTaken lasts until the merge its observers run at
void pickup_taken_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], PickupTaken);
    }
}

// TODO: Use System instead of Hook!
byte on_overlap_pickup(
    ecs *world,
    entity pickup,
    entity user)
{
    if (!zox_valid(pickup) ||
        !zox_valid(user))
    {
        return 0;
    }
    if (zox_getv(pickup, PickedUp) ||
        !zox_has(user, PickUpperer))
    {
        return 0;
    }
    // a fresh drop waits before it can be picked up, longer for the one that dropped it by hand (a link to one gone is none)
    const double dropper_wait = zox_get_link(world, pickup, PickupDropper) == user ? pickup_dropper_delay : 0;
    if (zox_has(pickup, PickupTime) &&
        zox_current_time < zox_getv(pickup, PickupTime) + dropper_wait)
    {
        return 0;
    }
    if (zox_has(user, Dead)) {
        zox_setv(pickup, PickedUp, pickup_state_none);
        return 0;
    }
    // animate + picked up state
    zox_setv(pickup, PickedUp, pickup_state_trigger);
    zox_setv(pickup, CollisionDisabled, 1);
    pickup_body_stop(world, pickup);
    lerp_to_entity(world, pickup, user, 0.1f, 0.6f);
    delay_event2(
        world,
        pickup_ending,
        user,
        pickup,
        0.6f);
    return 0;
}
