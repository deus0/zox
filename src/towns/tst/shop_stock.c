// tst: shop_stock, a shop's displays are stocked (sys/stock.c), in an all air chunk, a bare shop, shelf and loot group
//  - the same seed the same ware, a more settled place never one worth less, over 100 seeds some worth more
//  - as many places in a row as a group has loots have one of each
//  - a shelf in a shop has a ware at each of its places. One sold, its block's vode made again has the other alone, then none
//  - one outside a shop, or in a realm with no loot for shops, has none
//  - run: bash bsh/tst.sh shop_stock
#define zox_tst_stock_items 3
#define zox_tst_stock_seeds 100

static entity zox_tst_stock_vode(ecs* world, entity chunk, entity shelf, byte3 local) {
    const entity e = zox_new();
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, VoxelLocalPosition, local);
    zox_set_link(world, e, BlockLink, shelf);
    zox_set_link(world, e, ChunkLink, chunk);
    zox_add(e, StockDisplay);
    return e;
}

// the places of a shelf's vode with a ware, a bit each, stocked
static byte zox_tst_stock_places(ecs* world, entity chunk, entity shelf, byte3 local) {
    const entity vode = zox_tst_stock_vode(world, chunk, shelf, local);
    zox_run(world, zox_id(shop_stock_system));
    byte places = 0;
    zox_each_child(world, vode, zox_id(Ware), ware) {
        places |= 1 << zox_getv(ware, ChildIndex);
    }
    zox_tst_check(!zox_has(vode, StockDisplay), "a display is stocked for ever");
    zox_delete(vode);
    return places;
}

static byte zox_tst_shop_stock_ready(ecs* world) {
    return zox_tst_air_chunk(world) != 0;
}

static void zox_tst_shop_stock_check(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world), terrain = zox_tst_world_terrain, realm = zox_tst_world_realm;
    const entity group = spawn_loot_group(world, realm, "fixture shop loot"), shelf = zox_new();
    zox_add(group, LootOne);
    zox_add(shelf, BlockDisplayShelf);
    entity items[zox_tst_stock_items];
    for (byte i = 0; i < zox_tst_stock_items; i++) {
        items[i] = zox_new();
        zox_add(items[i], Item);
        zox_add_id(items[i], rarity_tag(i * 2));
        spawn_loot(world, group, items[i], 1, 1);
    }
    int unlike = 0, less = 0, more = 0;
    for (uint seed = 0; seed < zox_tst_stock_seeds; seed++) {
        const LootItem village = shop_pick(world, group, seed, 1), city = shop_pick(world, group, seed, 3);
        unlike += village.item != shop_pick(world, group, seed, 1).item;
        less += item_worth(world, city.item) < item_worth(world, village.item);
        more += item_worth(world, city.item) > item_worth(world, village.item);
    }
    zox_tst_check(!unlike && !less && more, "[%i] of a seed's wares unlike, [%i] of a city's worth less than a village's, [%i] more", unlike, less, more);
    byte kinds = 0;
    for (uint number = 7; number < 7 + zox_tst_stock_items; number++) {
        const entity item = shop_pick_kind(world, group, number, 666, 1).item;
        for (byte i = 0; i < zox_tst_stock_items; i++) {
            kinds |= (item == items[i]) << i;
        }
    }
    zox_tst_check(kinds == (1 << zox_tst_stock_items) - 1, "places in a row miss some of a group's loots, had [%i]", kinds);

    const byte3 local = { 4, 4, 4 };
    const int3 block = chunk_block_position(world, chunk, local);
    const entity town = zox_new();
    zox_add(town, Town);
    zox_tst_check(!zox_tst_stock_places(world, chunk, shelf, local), "a display in no shop has wares");
    const entity shop = spawn_shop(world, prefab_shop, town, 666, (int2) { block.x, block.z }, byte2_single(10), 0, 0);
    zox_tst_check(!zox_tst_stock_places(world, chunk, shelf, local), "a shop has wares with no loot for it");
    zox_add(group, ShopLoot);
    zox_tst_check(zox_tst_stock_places(world, chunk, shelf, local) == 3, "a shelf isn't full");
    terrain_set_active(world, terrain, block, 1);
    zox_tst_check(zox_tst_stock_places(world, chunk, shelf, local) == 2, "a ware sold is back, or its neighbour's gone");
    terrain_set_active(world, terrain, block, 3);
    zox_tst_check(!zox_tst_stock_places(world, chunk, shelf, local), "a shelf sold out has wares");
    terrain_set_active(world, terrain, block, 0);
    zox_delete(shop);
    zox_delete(town);
    zox_delete(group);
    zox_delete(shelf);
    for (byte i = 0; i < zox_tst_stock_items; i++) {
        zox_delete(items[i]);
    }
}

static void zox_tsts_shop_stock(void) {
    zox_tst_add("shop_stock", zox_tst_shop_stock_ready, zox_tst_shop_stock_check, 30);
    zox_tst_set_setup("shop_stock", NULL, 1);
    zox_tst_set_manual("shop_stock");
}
