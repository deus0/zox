// What a group gives, by a seed: the same seed the same loot
//  - each loot rolls from its place in its group and the seed, so one added at the end changes no other's
//  - only reads, what it gives is its caller's to make: items in a chest's slots, pickups in the world
#define loot_depth_max 8        // groups in groups: past it one is in itself, and it would never end

typedef struct {
    entity item;                // a realm's, its prefab
    byte quantity;
} LootItem;
zoxel_dynamic_array(LootItem)

static void loot_group_roll(ecs* world, entity group, uint seed, byte depth, LootItem_array_d* items);

static void loot_give(ecs* world, entity loot, uint* rng, byte depth, LootItem_array_d* items) {
    const entity group = zox_get_link(world, loot, LootLink), item = zox_get_link(world, loot, ItemLink);
    if (group) {
        loot_group_roll(world, group, seed_next(rng), depth + 1, items);
    } else if (item) {
        LootItem_array_d_add(items, (LootItem) { item, seed_next_range(rng, 1, zox_getv(loot, Quantity) + 1) });
    }
}

// which of a group's loots, by their shares; -1 with none
static int loot_pick(ecs* world, ordered_children loots, uint seed) {
    int total = 0, pick = -1;
    for (int i = 0; i < loots.length; i++) {
        total += zox_getv(loots.value[i], SpawnChance);
    }
    uint rng = seed_stream(seed, 0);
    for (int roll = seed_next_range(&rng, 0, total); total && roll >= 0;) {
        roll -= zox_getv(loots.value[++pick], SpawnChance);
    }
    return pick;
}

static void loot_group_roll(ecs* world, entity group, uint seed, byte depth, LootItem_array_d* items) {
    if (depth == loot_depth_max) {
        zox_loge("loot group [%s] is in itself", zox_getn(group));
        return;
    }
    const ordered_children loots = zox_get_ordered_children(world, group);
    const byte one = loots.length && zox_has(group, LootOne);
    const int pick = one ? loot_pick(world, loots, seed) : -1;
    for (int i = 0; i < loots.length; i++) {
        uint rng = seed_stream(seed, i + 1);
        if (one ? i == pick : seed_next_chance(&rng, zox_getv(loots.value[i], SpawnChance))) {
            loot_give(world, loots.value[i], &rng, depth, items);
        }
    }
}

// a group's loot, none of no group; its caller disposes it (dispose_LootItem_array_d)
LootItem_array_d* loot_roll(ecs* world, entity group, uint seed) {
    LootItem_array_d* items = create_LootItem_array_d(initial_dynamic_array_size);
    loot_group_roll(world, group, seed, 0, items);
    return items;
}
