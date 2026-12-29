// a building like a home's, its town's shop: not one a player is given
entity spawn_prefab_shop(ecs* world) {
    const entity e = spawn_prefab_home(world);
    zox_remove(e, Home);
    zox_add(e, ShopHouse);
    return e;
}
