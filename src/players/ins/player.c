entity spawn_player(
    ecs *world,
    entity prefab,
    entity game,
    entity app)
{
    zox_instance(prefab);
    zox_name("player");
    zox_set_parent(world, e, game);
    // adds all devices created in inputs module
    // entity app = zox_get_parent(world, game);
    // attach any device from app
    // TODO: Attach when connecting to player instead
    iter it2 = zox_children(world, app);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity device = it2.entities[j];
            if (zox_has(device, Device)) {
                zox_set_parent(world, device, e);
            }
        }
    }
    return e;
}
