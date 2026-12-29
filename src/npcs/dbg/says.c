// what npcs says of one in the npc view (ai/dbg/says.c): why it's on its way or stays in, by what npc_day_system goes by, and its home
static int npc_says_day(ecs* world, entity npc, char* text, int size) {
    if (zox_has(npc, Stays)) {
        return snprintf(text, size, "in for the night");
    }
    const entity terrain = zox_get_link(world, npc, TerrainLink);
    if (zox_getv(npc, Behaviour) != zox_behaviour_path || !zox_valid(zox_get_link(world, npc, HomeLink)) || !zox_valid(terrain)) {
        return 0;
    }
    return snprintf(text, size, npc_is_night(world, npc, zox_get_link(world, terrain, RealmLink)) ? "home for the night" : "out for the day");
}

static int npc_says_home(ecs* world, entity npc, char* text, int size) {
    const entity house = zox_get_link(world, npc, HomeLink), terrain = zox_get_link(world, npc, TerrainLink);
    if (!zox_valid(house) || !zox_valid(terrain)) {
        return zox_has(npc, Villager) ? snprintf(text, size, "none") : 0;
    }
    const TownHome h = town_home(world, house);
    const float scale = zox_getv(terrain, BlockScale);
    const float3 middle = { (h.center.x + 0.5f) * scale, 0, (h.center.y + 0.5f) * scale };
    const char* kind = home_type(h.style)->name;
    return snprintf(text, size, "%s, %.0f m off, bed %i/%i", kind, npc_says_off(world, npc, middle),
        npc_bed(world, npc, house) + 1, home_beds(&h));
}

static void npc_says_npcs(ecs* world) {
    npc_says_add(world, "why", npc_says_day);
    npc_says_add(world, "home", npc_says_home);
}
