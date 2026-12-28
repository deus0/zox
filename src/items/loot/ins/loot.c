// a realm's loot group, its loots added after (spawn_loot, spawn_loot_of): in order, as each rolls by its place in it
entity spawn_loot_group(ecs* world, entity realm, const char* name) {
    const entity e = zox_new();
    zox_set_unique_name(e, name);
    zox_add(e, LootGroup);
    zox_add_ordered_children(e);
    zox_set_parent(world, e, realm);
    return e;
}

static entity spawn_loot_chance(ecs* world, entity group, byte chance) {
    const entity e = zox_new();
    zox_setv(e, SpawnChance, chance);
    zox_set_parent_non_fragment(world, e, group);
    return e;
}

// an item (a realm's, its prefab) in a group: 1 up to quantity of it
entity spawn_loot(ecs* world, entity group, entity item, byte chance, byte quantity) {
    const entity e = spawn_loot_chance(world, group, chance);
    zox_setv(e, Quantity, quantity);
    zox_set_link(world, e, ItemLink, item);
    return e;
}

// another group in a group: what that one gives
entity spawn_loot_of(ecs* world, entity group, entity other, byte chance) {
    const entity e = spawn_loot_chance(world, group, chance);
    zox_set_link(world, e, LootLink, other);
    return e;
}
