// a town's elder's house: a hall (home_types' elder), its floor raised over the ground, the elder's name on its sign, which is their
//  town's seed's as theirs is (npcs/sys/elder.c)
entity spawn_elder_house(ecs* world, entity prefab, entity town, lint town_seed, int2 position, byte2 size, byte floor, byte facing) {
    const byte raised = home_type(home_type_elder)->raised;
    const entity e = spawn_home(world, prefab, town, town_seed, position, size, int_min(floor + raised, 255), facing);
    zox_setv(e, HomeStyle, home_type_elder);
    zox_setv(e, HomeHeight, home_height_of(home_type_elder));
    char given[64], name[80];
    snprintf(name, sizeof(name), "Elder %s", generate_name(town_seed, given));
    set_ZoxName(world, e, name);
    return e;
}
