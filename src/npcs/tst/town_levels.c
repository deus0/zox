// tst: town_levels, an npc's levels over its kind's by where it's met (npc_raise_levels), on bare entities
//  - a villager in a town of a town's region: within a quarter of settled_levels, not all the same. In a village less,
//    out of both none, nor a critter in one
//  - run: bash bsh/tst.sh town_levels
static entity zox_tst_town_levels_place(ecs* world, entity region, int2 at) {
    const entity town = zox_new();
    zox_set_parent(world, town, region);
    zox_add(town, Town);
    zox_setv(town, BlockPosition2, at);
    zox_setv(town, TownSize, byte2_single(100));
    return town;
}

// the least and the most levels a kind is raised at a place
static int2 zox_tst_town_levels_range(ecs* world, entity kind, int2 at) {
    int2 range = { 255, 0 };
    for (uint seed = 0; seed < 64; seed++) {
        const entity e = zox_new();
        npc_raise_levels(world, e, kind, 0, at, seed, 0);
        const int levels = zox_has(e, LevelsRaise) ? zox_getv(e, LevelsRaise) : 0;
        range = (int2) { int_min(range.x, levels), int_max(range.y, levels) };
        zox_delete(e);
    }
    return range;
}

static byte zox_tst_town_levels_ready(ecs* world) {
    const entity region = zox_new(), villager = zox_new(), critter = zox_new();
    zox_setv(region, RegionSettled, settled_town);
    zox_add(villager, Villager);
    zox_add(critter, Critter);
    const int2 at = { 5000, 5000 }, by = { 5400, 5000 }, out = { 5200, 5000 };
    zox_tst_town_levels_place(world, region, at);
    const entity village = zox_tst_town_levels_place(world, region, by);
    zox_add(village, Village);
    const int about = settled_levels[settled_town];
    const int2 town = zox_tst_town_levels_range(world, villager, at), village_range = zox_tst_town_levels_range(world, villager, by);
    zox_tst_check(town.x == about - about / 4 && town.y == about + about / 4, "a town of [%i] raises its people [%i] to [%i]",
        about, town.x, town.y);
    zox_tst_check(village_range.x && village_range.y < town.x, "a village raises its people [%i] to [%i]", village_range.x, village_range.y);
    zox_tst_check(!zox_tst_town_levels_range(world, villager, out).y, "a villager out of town is raised");
    zox_tst_check(!zox_tst_town_levels_range(world, critter, at).y, "a critter in a town is raised");
    zox_delete(region);
    zox_delete(critter);
    zox_delete(villager);
    return 1;
}
