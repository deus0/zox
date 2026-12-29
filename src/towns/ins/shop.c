// a town's shop (home_types' shop, fun/shop.c), its merchant's name on its sign, its seed's as theirs is (npcs/sys/merchant.c)
entity spawn_shop(ecs* world, entity prefab, entity town, lint seed, int2 position, byte2 size, byte floor, byte facing) {
    const entity e = spawn_home(world, prefab, town, seed, position, size, floor, facing);
    zox_setv(e, HomeStyle, home_type_shop);
    zox_setv(e, HomeHeight, home_height_of(home_type_shop));
    char given[64], name[80];
    snprintf(name, sizeof(name), "%s's Wares", generate_name(seed, given));
    set_ZoxName(world, e, name);
    return e;
}
