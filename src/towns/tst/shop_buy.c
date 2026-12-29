// tst: shop_buy, a ware taken, put back, paid for (vodes/wares), in an all air chunk, a bare shop, shelf, coins and buyer
//  - paying: every price up to what a purse has is paid to the coin, never more of a coin than it has, a price past it not at all
//  - the buyer looks at the shelf's lower ware, not the one over it, and a use takes that one: carried, unseen on its shelf
//  - a use on its empty place puts it back
//  - short of coins, out of the shop or dead, nothing's paid or sold: it's back in its place
//  - paid for it's the buyer's, the coins less its price, its place sold and the other's not. A slot some is taken from is told
//  - run: bash bsh/tst.sh shop_buy
static entity zox_tst_buy_item(ecs* world, entity realm, const char* name) {
    const entity e = zox_ins_named(world, prefab_item_stackable);
    zox_make_prefab(e);
    set_ZoxName(world, e, name);
    zox_set_parent(world, e, realm);
    return e;
}

static entity zox_tst_buy_coin(ecs* world, entity realm, byte level) {
    const entity e = zox_tst_buy_item(world, realm, "coin");
    zox_add(e, Coin);
    zox_setv(e, ByteValue, level);
    return e;
}

static void zox_tst_buy_purse(void) {
    const purse p = { .coin = { 1, 1, 1 }, .count = { 7, 0, 2 }, .total = 7 + 200 };
    int wrong = 0, paid[coins_max];
    for (uint price = 1; price <= p.total; price++) {
        memset(paid, 0, sizeof(paid));
        const byte pays = purse_price(&p, price, paid);
        wrong += !pays || paid[0] + paid[1] * 10 + paid[2] * 100 != (int) price;
        for (byte i = 0; i < 3; i++) {
            wrong += paid[i] > (int) p.count[i];
        }
    }
    zox_tst_check(!wrong, "[%i] prices of [%u] paid wrong", wrong, p.total);
    zox_tst_check(!purse_price(&p, p.total + 1, paid), "more than it has was paid");
}

static void zox_tst_buy_take(ecs* world, entity buyer) {
    zox_run(world, zox_id(ware_look_system));
    zox_setv(buyer, TriggerActionB, zox_dirty_active);
    zox_run(world, zox_id(ware_take_system));
    zox_setv(buyer, TriggerActionB, 0);
}

// some of an item taken off a buyer: its slot is to show it
static byte zox_tst_buy_shown(ecs* world, entity buyer, entity item) {
    byte shown = 0;
    zox_each_child(world, zox_get_child_by_id(world, buyer, zox_id(Inventory)), zox_id(Slot), slot) {
        zox_remove(slot, DataDirty);
    }
    take_user_items(world, buyer, item, 1);
    zox_each_child(world, zox_get_child_by_id(world, buyer, zox_id(Inventory)), zox_id(Slot), told) {
        shown += zox_has(told, DataDirty);
    }
    return shown == 1;
}

static byte zox_tst_shop_buy_ready(ecs* world) {
    return zox_tst_air_chunk(world) != 0;
}

static void zox_tst_shop_buy_check(ecs* world) {
    zox_tst_buy_purse();
    const entity chunk = zox_tst_air_chunk(world), terrain = zox_tst_world_terrain, realm = zox_new(), town = zox_new(), shelf = zox_new();
    const byte3 local = { 4, 4, 4 };
    const int3 block = chunk_block_position(world, chunk, local);
    const float scale = zox_getv(terrain, BlockScale);
    const float3 middle = float3_scale(float3_add(int3_to_float3(block), float3_single(0.5f)), scale);
    zox_add(town, Town);
    zox_add(shelf, BlockDisplayShelf);
    const entity shop = spawn_shop(world, prefab_shop, town, 666, (int2) { block.x, block.z }, byte2_single(10), 0, 0);
    const entity item = zox_tst_buy_item(world, realm, "ware"), copper = zox_tst_buy_coin(world, realm, 1), silver = zox_tst_buy_coin(world, realm, 2);
    const entity vode = zox_new();
    zox_setv(vode, Position3D, middle);
    zox_setv(vode, VoxelLocalPosition, local);
    zox_set_link(world, vode, BlockLink, shelf);
    zox_set_link(world, vode, ChunkLink, chunk);
    entity wares[2];
    for (byte i = 0; i < 2; i++) {
        wares[i] = spawn_ware(world, vode, i, item, 3, 0, scale);
        zox_set_link(world, wares[i], ShopLink, shop);
    }

    // looks at the lower one from a block and a half off
    const float3 lower = zox_getv(wares[0], Position3D), at = float3_add(lower, (float3) { 0, 0, 1.5f * scale });
    const entity buyer = zox_new();
    zox_setv(buyer, Position3D, at);
    zox_setv(buyer, RaycastAim, lower);
    zox_setv(buyer, RaycastRange, 3 * scale);
    zox_set(buyer, RaycastVoxelData, { 0 });
    zox_setv(buyer, TriggerActionB, 0);
    zox_set_link(world, buyer, TerrainLink, terrain);
    zox_add(spawn_slots(world, buyer, 4), Inventory);
    zox_tst_buy_take(world, buyer);
    zox_tst_check(zox_get_link(world, buyer, CarryLink) == wares[0], "a use took [%s], not the ware it's on",
        zox_getn(zox_get_link(world, buyer, CarryLink)));
    zox_tst_check(zox_has(wares[0], Invisible) && !zox_has(wares[1], Invisible), "the ware in hand still lies on its shelf, or its neighbour's gone");
    zox_tst_buy_take(world, buyer);
    zox_run(world, zox_id(unlink_system));
    zox_tst_check(!zox_get_link(world, buyer, CarryLink) && !zox_has(wares[0], Invisible), "a use on its empty place didn't put it back");
    zox_tst_buy_take(world, buyer);

    give_item(world, buyer, copper, 2);
    zox_tst_check(!ware_pay(world, buyer) && count_user_items(world, buyer, copper) == 2 && !count_user_items(world, buyer, item),
        "short of coins it paid, or has the ware");
    zox_run(world, zox_id(shop_left_system));
    zox_tst_check(zox_get_link(world, buyer, CarryLink) == wares[0], "in its shop it's out of the hand");
    zox_setv(buyer, Position3D, float3_add(at, (float3) { 100 * scale, 0, 0 }));
    zox_run(world, zox_id(shop_left_system));
    zox_run(world, zox_id(unlink_system));
    zox_tst_check(!zox_get_link(world, buyer, CarryLink) && !zox_has(wares[0], Invisible), "carried out of its shop it isn't back in its place");
    zox_tst_check(!terrain_active_at(world, terrain, block), "a place nothing's paid for is sold");

    zox_setv(buyer, Position3D, at);
    zox_tst_buy_take(world, buyer);
    zox_add(buyer, Dead);
    zox_run(world, zox_id(unlink_system));
    zox_tst_check(!zox_get_link(world, buyer, CarryLink) && !zox_has(wares[0], Invisible), "died with, it isn't back in its place");
    zox_remove(buyer, Dead);

    zox_tst_buy_take(world, buyer);
    give_item(world, buyer, silver, 1);
    zox_tst_check(ware_pay(world, buyer), "it didn't pay with the coins it has");
    const uint left = count_user_items(world, buyer, copper) + 10 * count_user_items(world, buyer, silver);
    zox_tst_check(left == 12 - 3 * item_worth(world, item), "[%u] of 12 is left, the wares' price [%u]", left, 3 * item_worth(world, item));
    zox_tst_check(count_user_items(world, buyer, item) == 3, "it has [%u] of what it paid for", count_user_items(world, buyer, item));
    zox_tst_check(!zox_valid(wares[0]) && zox_valid(wares[1]) && terrain_active_at(world, terrain, block) == 1, "its place isn't the one sold");
    zox_tst_check(zox_tst_buy_shown(world, buyer, item), "its slot wasn't told a count was taken, it shows the old one");
    terrain_set_active(world, terrain, block, 0);
    zox_delete(buyer);
    zox_delete(vode);
    zox_delete(shelf);
    zox_delete(shop);
    zox_delete(town);
    zox_delete(realm);
}

static void zox_tsts_shop_buy(void) {
    zox_tst_add("shop_buy", zox_tst_shop_buy_ready, zox_tst_shop_buy_check, 30);
    zox_tst_set_setup("shop_buy", NULL, 1);
    zox_tst_set_manual("shop_buy");
}
