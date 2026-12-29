// what an npc is called: a villager by a name of its own, from its seed, one with a place of its own by what it is too ("Elder
//  Boney": the one to look for). NULL: it's called what its kind is
const char* npc_own_name(ecs* world, entity kind, uint seed, char* name, size_t size) {
    if (!zox_has(kind, Villager)) {
        return NULL;
    }
    char given[64];
    generate_name(seed, given);
    if (zox_has(kind, Elder) || zox_has(kind, Merchant)) {
        snprintf(name, size, "%.24s %.32s", zox_has(kind, Elder) ? zox_getv(kind, ZoxName) : "Merchant", given);
    } else {
        snprintf(name, size, "%s", given);
    }
    return name;
}
