// where a villager lives: a house of its town with a bed free, by a link to it (HomeLink). Nothing's saved, they move in again each time
//  - an elder has the elder's house, a merchant their shop, the rest the homes. A player's own, the one they wake up in, is theirs alone

// its bed in its house, by how many of who live there came first; as many as there are beds or more: it has none
static byte npc_bed(ecs* world, entity e, entity house) {
    byte bed = 0;
    zox_each_linked(world, HomeLink, house, other) {
        bed += other < e;
    }
    return bed;
}

static byte home_is_players(ecs* world, const TownHome* h, float scale) {
    byte is_players = 0;
    zox_each_begin(Player);
        is_players |= zox_has(e, HomePosition) && home_holds(h, real_position_to_block_position(zox_getv(e, HomePosition), scale));
    zox_each_end();
    return is_players;
}

// the house closest to it in its town with a bed free, 0 if there's none
static entity npc_find_home(ecs* world, entity e, float3 position, float scale) {
    const int3 at = real_position_to_block_position(position, scale);
    const entity town = town_at(world, (int2) { at.x, at.z });
    if (!town) {
        return 0;
    }
    entity found = 0;
    float closest = FLT_MAX;
    const entity kind = zox_has(e, Elder) ? zox_id(ElderHouse) : zox_has(e, Merchant) ? zox_id(ShopHouse) : zox_id(Home);
    zox_each_child(world, town, kind, house) {
        const TownHome h = town_home(world, house);
        const float distance = int2_distance(h.center, (int2) { at.x, at.z });
        byte live = 0;
        zox_each_linked(world, HomeLink, house, other) {
            live += other != e;
        }
        if (distance < closest && live < home_beds(&h) && !home_is_players(world, &h, scale)) {
            found = house;
            closest = distance;
        }
    }
    return found;
}

// if it's night to it: by how dark its realm's sky is, some call it that sooner than others so a town doesn't turn home all at once
//  (about 20 seconds from first to last)
static byte npc_is_night(ecs* world, entity e, entity terrain) {
    float3 light, towards, color;
    if (!realm_sky_light(world, zox_get_link(world, terrain, RealmLink), terrain, &light, &towards, &color)) {
        return 0;
    }
    const uint rolled = (uint) position_seed((uint) e, int3_zero) % 1000;
    return float_max(light.x, float_max(light.y, light.z)) < 0.35f + 0.4f * rolled / 1000;    // a sunset can be any colour
}
