// the town a terrain's new players start in: the realm's pick of all its regions' (a random region often had none), or
//  the closest to a place. busy until its regions are all made, 0 with none
//  - not a draw (npcs' draws moved it, the town changed run to run): ranked first by the realm's "player town" seed and
//    its place, whatever order the regions list them in
static entity start_town(ecs* world, entity realm, entity terrain, const float3* by, byte* busy) {
    const uint pick = (uint) seed_of(zox_getv(realm, Seed), "player town", 0);
    const float scale = zox_getv(terrain, BlockScale);
    entity best = 0;
    double best_rank = 0;
    byte regions = 0, generating = 0;
    zox_each_child(world, terrain, zox_id(Region), region) {
        regions = 1;
        generating |= zox_has(region, Generating);
        zox_each_child(world, region, zox_id(Town), town) {
            const int2 at = zox_getv(town, BlockPosition2);
            const float2 off = by ? (float2) { at.x * scale - by->x, at.y * scale - by->z } : float2_zero;
            const double rank = by ? off.x * off.x + off.y * off.y : position_seed2(pick, at);
            if (!best || rank < best_rank) {
                best = town;
                best_rank = rank;
            }
        }
    }
    *busy = !regions || generating;
    return best;
}

// a player asks where its new game starts (SpawnPlaceAsked, player_characters): local coop's all in one town (the terrain's
//  TownLink), each by the bed of their own home, their respawn too. With no town, side by side
void town_start_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        const entity terrain = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
        if (!zox_valid(terrain)) {
            continue;
        }
        const byte player_index = get_player_index(e);
        entity town = zox_disable_towns ? 0 : zox_get_link(world, terrain, TownLink);
        if (!zox_disable_towns && !zox_valid(town)) {
            // the first player loaded its game, it picked none: the town closest to it
            const entity camera = player_index ? zox_get_link(world, zox_players[0], CameraLink) : 0;
            const float3 by = zox_valid(camera) ? zox_getv(camera, Position3D) : float3_zero;
            byte busy;
            town = start_town(world, realm, terrain, zox_valid(camera) ? &by : NULL, &busy);
            if (busy) {
                continue;
            }
            if (town) {
                zox_set_link(world, terrain, TownLink, town);
            }
        }
        // its homes spawn a frame after it
        if (town && zox_has(town, GenerateTown) && zox_getv(town, GenerateTown)) {
            continue;
        }
        const float scale = zox_getv(terrain, BlockScale);
        const int2 middle = town ? zox_getv(town, BlockPosition2) : (int2) { player_index * 3, 0 };
        int3 start = { middle.x, 8, middle.y };
        byte shared = 0;
        const entity home = town ? town_home_for(world, town, player_index, &shared) : 0;
        if (home) {
            const TownHome h = town_home(world, home);
            const int2 beside = build_turn(h.facing, shared * 2 % int_max(1, home_half_local(&h).x * 2 - 1), 0);
            start = int3_add(home_bed_stand_block(&h), (int3) { beside.x, 0, beside.y });
            zox_setv(e, HomePosition, home_bed_respawn(world, home, scale, zox_getv(prefab_character3_player, Bounds3D).y));
        } else if (zox_has(e, HomePosition)) {
            zox_remove(e, HomePosition);
        }
        zox_setv(e, SpawnPosition, block_position_to_real_position(start, scale));
        zox_remove(e, SpawnPlaceAsked);
    }
    zox_sys_on_end();
} zoxd_system(town_start_system);
