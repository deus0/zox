zox_tag(PickupDropper);    // link: the character that dropped it by hand, it waits longer to take it (pickup_dropper_delay)
zox_tag(ActionDrop);       // an input action: drops what the picked actionbar slot holds, a press one, held all (doc/modules/pickups.md)

void zox_components_pickups(ecs* world) {
    zoxd_nf_link(PickupDropper);
    zoxd_tag(ActionDrop);
}
