// A shop's merchant (doc/design/shops.md): behind its counter (shop_merchant_block), facing its door, the same person each time by its
//  shop's seed, whose name is on its sign (towns/ins/shop.c)
//  - spawned as the elder is, by the chunk its place is in (MerchantLink)
//  - which of the realm's merchant kinds: the poorest in a village, the richest in a city, by their rarity

// the shop whose merchant's place is in this chunk, 0 for none
static entity shop_merchant_in(ecs* world, int3 chunk_block, int length, TownHome* shop, int3* at) {
    entity found = 0;
    zox_each_begin(ShopHouse);
        const TownHome h = town_home(world, e);
        const int3 place = shop_merchant_block(&h), in = int3_sub(place, chunk_block);
        if (in.x >= 0 && in.y >= 0 && in.z >= 0 && in.x < length && in.y < length && in.z < length) {
            found = e;
            *shop = h;
            *at = place;
        }
    zox_each_end();
    return found;
}

// the merchant kind a place can have: as far up them, poorest first, as the place is settled
static entity merchant_type(ecs* world, const entity* types, uint types_count, byte settled) {
    entity type = 0;
    byte left = settled;
    for (byte r = 0; r < 5 && left; r++) {
        for (uint k = 0; k < types_count && left; k++) {
            if (zox_has(types[k], Merchant) && zox_has_id(types[k], rarity_tag(r))) {
                type = types[k];
                left--;
            }
        }
    }
    return type;
}

static byte npc_spawn_merchant(ecs* world, entity chunk, entity realm, entity terrain, byte depth, int3 chunk_block, float scale,
    const entity* types, uint types_count, byte distance, byte invisible)
{
    TownHome h;
    int3 at;
    const entity shop = zox_valid(zox_get_link(world, chunk, MerchantLink)) ? 0 : shop_merchant_in(world, chunk_block, octree_size(depth), &h, &at);
    const entity type = shop ? merchant_type(world, types, types_count, town_settled(world, zox_get_parent(world, shop))) : 0;
    return type && npc_spawn_placed(world, chunk, zox_id(MerchantLink), realm, terrain, type, "Merchant", h.seed, at, h.facing, scale,
        distance, invisible);
}
