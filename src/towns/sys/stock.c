// a shop's stock (doc/design/shops.md): each place of the displays in it has a ware of its realm's ShopLoot, the same each time by its shop's
//  seed and where it is
//  - a shelf's places take the group's loots in turn (its kinds, potions then hats), so every shop has some of each: numbered along a wall
//    and on up it, from its shop's own start. A stand has one of any kind
//  - the bigger the town the dearer: rolled once more for each step it's settled (town_settled), what's worth the most kept
//  - its displays' vodes stocked as they spawn (StockDisplay), once what they get has its mesh; what's sold there stays empty
#define shop_shelf_row 5        // places on from a shelf to the one over it: two rows of the least shop's 3 blocks run through 11 loots

static entity shop_at(ecs* world, int3 block) {
    entity found = 0;
    zox_each_begin(ShopHouse);
        const TownHome h = town_home(world, e);
        found = abs(block.x - h.center.x) <= h.half.x && abs(block.z - h.center.y) <= h.half.y ? e : found;
    zox_each_end();
    return found;
}

static entity shop_at_position(ecs* world, entity terrain, float3 position) {
    return shop_at(world, real_position_to_block_position(position, zox_getv(terrain, BlockScale)));
}

// one of a group's by a seed, the dearest of a roll for each step settled
static LootItem shop_pick(ecs* world, entity group, uint seed, byte settled) {
    LootItem best = { 0 };
    uint most = 0;
    for (byte i = 0; i < settled; i++) {
        LootItem_array_d* loot = loot_roll(world, group, seed_stream(seed, i));
        for (size_t j = 0; j < loot->size; j++) {
            const uint worth = item_worth(world, loot->data[j].item);
            if (worth > most) {
                most = worth;
                best = loot->data[j];
            }
        }
        dispose_LootItem_array_d(loot);
    }
    return best;
}

// one of a group's kind, its loots in turn: a loot that's an item is that one
static LootItem shop_pick_kind(ecs* world, entity group, uint number, uint seed, byte settled) {
    const ordered_children kinds = zox_get_ordered_children(world, group);
    if (!kinds.length) {
        return (LootItem) { 0 };
    }
    const entity kind = kinds.value[number % kinds.length], item = zox_get_link(world, kind, ItemLink);
    return item ? (LootItem) { item, zox_getv(kind, Quantity) } : shop_pick(world, zox_get_link(world, kind, LootLink), seed, settled);
}

// a display's vode's wares spawned, 0 while one's mesh isn't ready
static byte shop_stock_display(ecs* world, entity vode, entity shop, entity group, entity terrain, int3 block) {
    const entity display = zox_get_link(world, vode, BlockLink);
    const byte places = block_ware_places(world, display), shelf = zox_has(display, BlockDisplayShelf);
    const byte settled = byte_max(town_settled(world, zox_get_parent(world, shop)), settled_village);
    const uint shop_seed = zox_getv(shop, Seed), seed = position_seed(shop_seed, block);
    const TownHome h = town_home(world, shop);
    const int along = block.x - h.center.x + h.half.x + block.z - h.center.y + h.half.y;     // from the shop's corner, so none under 0
    const uint first = shop_seed % 1024 + along * places + int_max(0, block.y - h.floor) * shop_shelf_row;
    LootItem picks[2];
    for (byte i = 0; i < places; i++) {
        picks[i] = shelf ? shop_pick_kind(world, group, first + i, seed_stream(seed, i), settled) :
            shop_pick(world, group, seed_stream(seed, i), settled);
        if (picks[i].item && !item_mesh_ready(world, picks[i].item)) {
            return 0;
        }
    }
    const byte direction = block_data_direction(terrain_block_data_at(world, terrain, block));
    for (byte i = 0; i < places; i++) {
        if (picks[i].item && !ware_sold(world, terrain, block, i)) {
            const entity ware = spawn_ware(world, vode, i, picks[i].item, picks[i].quantity, direction, zox_getv(terrain, BlockScale));
            zox_set_link(world, ware, ShopLink, shop);
        }
    }
    return 1;
}

void shop_stock_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelLocalPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelLocalPosition, local);
        const entity chunk = zox_get_link(world, e, ChunkLink), terrain = zox_get_parent(world, chunk);
        const int3 block = chunk_block_position(world, chunk, local->value);
        const entity shop = shop_at(world, block), group = zox_get_child_by_id(world, zox_get_parent(world, terrain), zox_id(ShopLoot));
        if (!shop || !group || shop_stock_display(world, e, shop, group, terrain, block)) {
            zox_remove(e, StockDisplay);
        }
    }
    zox_sys_on_end();
} zoxd_system(shop_stock_system);
