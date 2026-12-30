// one on a 2D ground, its picture a group's first flow (textures/ins/group.c), reached this far from its middle
//  - what it gives is its caller's: an item (ItemLink, Quantity) or experience (ExperienceValue)
entity spawn_pickup2(ecs* world, entity parent, entity group, float2 position, float scale) {
    zox_instance(prefab_pickup2);
    zox_name("pickup2");
    zox_setv(e, Position2, position);
    zox_setv(e, Scale1, scale);
    zox_setv(e, SphereRadius, scale / 2);
    zox_setv(e, PickupTime, zox_current_time + pickup_delay);
    add_flow_player(world, e, group);
    show_flow(world, e, zox_get_child_by_id(world, group, zox_id(Flow)), 0);
    zox_set_parent(world, e, parent);
    return e;
}
