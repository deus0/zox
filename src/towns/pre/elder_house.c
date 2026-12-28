// a building like a home's, its town's elder's: not one a player is given
entity spawn_prefab_elder_house(ecs* world) {
    const entity e = spawn_prefab_home(world);
    zox_remove(e, Home);
    zox_add(e, ElderHouse);
    return e;
}
