zox_tag(Pickup);
zox_tag(PickUpperer);
zox_tag(PickupTaken);      // event: a pickup was taken (fun/collision.c), removed at the merge
zox_tag(PickupItemLink);   // the item just taken, on its taker
zoxc_state(PickedUp);
zox_tag(PickupTaker);      // link: who touched it first, it flies to them (eve/taker.c). Said by whatever finds touches, on a worker
zoxc_double(PickupTime);    // when it can be picked up from, 0 at once
zox_tag(PickupDropper);    // link: the character that dropped it by hand, it waits longer to take it (pickup_dropper_delay)
zox_tag(ActionDrop);       // an input action: drops what the picked actionbar slot holds, a press one, held all (doc/modules/pickups.md)

void zox_components_pickups(ecs* world) {
    zoxd_tag(Pickup);
    zoxd_tag(PickUpperer);
    zoxd_tag(PickupTaken);
    zoxd_nf_link(PickupItemLink);
    zoxd_state(PickedUp);
    zoxd_nf_link(PickupTaker);
    zoxd_double(PickupTime);
    zoxd_nf_link(PickupDropper);
    zoxd_tag(ActionDrop);
}
