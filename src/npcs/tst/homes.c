// tst: npc_homes, villagers have a bed of a house of their town, go home at dusk and out in the morning (fun/homes.c, sys/homes.c)
//  - bare: flat ground's heat two chunks wide, a town of three houses with nothing built, villagers moved a step a frame towards their targets
//  - the first has the closest house though others are free, the rest what's left: a bed each, none in the player's own house, one homeless.
//    One more put in a full house gives it up
//  - the sun going down a little a frame: none is off home by day, half way it's night to about half, the homeless and a kept one never, one
//    talked to once that's over
//  - home, each stays by a bed of its own, and isn't sent there again: one that wanders strolls off as it
//    gets there. When it's light they're out where they were
//  - one on a smooth terrain, that has no blocks and so no houses, goes on without a home
//  - run: bash bsh/tst.sh npc_homes
#define zox_tst_homes_ground 4
#define zox_tst_homes_villagers 4
static byte zox_tst_homes_stage;
static entity zox_tst_homes_realm, zox_tst_homes_terrain, zox_tst_homes_smooth, zox_tst_homes_town, zox_tst_homes_player, zox_tst_homes_kept, zox_tst_homes_hill;
static entity zox_tst_homes_chunk[2], zox_tst_homes_house[3], zox_tst_homes_npc[zox_tst_homes_villagers];
static float zox_tst_homes_time;
static int zox_tst_homes_nights = -1;       // to how many it's night half way into dusk
static int zox_tst_homes_ways[zox_tst_homes_villagers];     // times each went on its way home
static byte zox_tst_homes_going[zox_tst_homes_villagers];
static const byte zox_tst_homes_beds[3] = { 1, 2, 0 };      // the third's the player's
static const float2 zox_tst_homes_at[zox_tst_homes_villagers] = { { 9.5f, 2.5f }, { 12.5f, 13.5f }, { 14.5f, 2.5f }, { 28.5f, 14.5f } };

static float3 zox_tst_homes_stand(float2 at) {
    return (float3) { at.x, zox_tst_homes_ground + 0.4f, at.y };
}

static entity zox_tst_homes_villager(ecs* world, float2 at) {
    const entity e = zox_new();
    zox_add(e, Npc);
    zox_add(e, Villager);
    zox_set_link(world, e, TerrainLink, zox_tst_homes_terrain);
    zox_setv(e, Position3D, zox_tst_homes_stand(at));
    zox_setv(e, HomePosition, zox_tst_homes_stand(at));
    zox_setv(e, Bounds3D, ((float3) { 0.3f, 0.4f, 0.3f }));
    zox_setv(e, CombatState, zox_combat_peace);
    zox_setv(e, Behaviour, zox_behaviour_wander);
    zox_setv(e, DefaultBehaviour, zox_behaviour_wander);
    zox_setv(e, TargetPosition, float3_zero);
    zox_setv(e, MoveToBuffer, 0);
    zox_setv(e, AttackAt, 0);
    return e;
}

static entity zox_tst_homes_build(ecs* world, int2 center, byte size) {
    const entity e = zox_new();
    zox_add(e, Home);
    zox_setv(e, BlockPosition2, center);
    zox_setv(e, HomeSize, byte2_single(size));
    zox_setv(e, HomeStyle, 0);
    zox_setv(e, HomeFloor, zox_tst_homes_ground - 2);
    zox_setv(e, HomeFacing, 0);
    zox_setv(e, HomeHeight, home_height_of(0));
    zox_setv(e, Seed, 1);
    zox_set_parent(world, e, zox_tst_homes_town);
    return e;
}

static void zox_tst_homes_clock(ecs* world, float time_of_day) {
    zox_tst_homes_time = time_of_day;
    zox_setv(zox_tst_homes_realm, ClockTime, (time_of_day - sun_day_start + 1) * sun_day_length);
}

static float zox_tst_homes_light(ecs* world) {
    float3 light = float3_zero, towards, color;
    realm_sky_light(world, zox_tst_homes_realm, zox_tst_homes_terrain, &light, &towards, &color);
    return float_max(light.x, float_max(light.y, light.z));
}

static void zox_tst_homes_begin(ecs* world) {
    const entity realm = zox_tst_homes_realm = zox_new();
    zox_tst_homes_clock(world, 0.5f);
    spawn_sun(world, realm, color_rgb_white);
    const byte depth = 4;
    const entity terrain = zox_tst_homes_terrain = zox_new();
    zox_set_link(world, terrain, RealmLink, realm);
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, depth);
    ChunkLinks links = { .value = create_int3_hashmap(2) };
    zox_set_ptr(terrain, ChunkLinks, links);
    for (byte i = 0; i < 2; i++) {
        const entity chunk = zox_tst_homes_chunk[i] = zox_new();
        zox_set(chunk, VoxelNodeQueue, { 0 });
        zox_set(chunk, NaviOctree, octree_leaf_init(navi_none));
        NaviOctree* heat = zox_getm(chunk, NaviOctree);
        for (byte x = 0; x < 16; x++) for (byte z = 0; z < 16; z++) for (byte y = 0; y < navi_drop; y++) {
            set_NaviOctree(heat, depth, (byte3) { x, zox_tst_homes_ground + y, z }, navi_mild);
        }
        reduce_NaviOctree(heat);
        int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, (int3) { i, 0, 0 }, chunk);
    }
    zox_tst_homes_town = zox_new();
    zox_add(zox_tst_homes_town, Town);
    zox_setv(zox_tst_homes_town, BlockPosition2, ((int2) { 16, 8 }));
    zox_setv(zox_tst_homes_town, TownSize, ((byte2) { 40, 40 }));
    zox_tst_homes_house[0] = zox_tst_homes_build(world, (int2) { 5, 8 }, 6);
    zox_tst_homes_house[1] = zox_tst_homes_build(world, (int2) { 23, 8 }, 8);
    zox_tst_homes_house[2] = zox_tst_homes_build(world, (int2) { 13, 8 }, 6);
    zox_tst_homes_player = zox_new();
    zox_add(zox_tst_homes_player, Player);
    zox_setv(zox_tst_homes_player, HomePosition, zox_tst_homes_stand((float2) { 12.5f, 7.5f }));
    zox_tst_homes_npc[0] = zox_tst_homes_villager(world, zox_tst_homes_at[0]);
    zox_tst_homes_smooth = zox_new();
    zox_set_link(world, zox_tst_homes_smooth, RealmLink, realm);
    zox_tst_homes_hill = zox_tst_homes_villager(world, zox_tst_homes_at[0]);
    zox_set_link(world, zox_tst_homes_hill, TerrainLink, zox_tst_homes_smooth);
}

static int zox_tst_homes_live(ecs* world, entity house) {
    int live = 0;
    zox_each_linked(world, HomeLink, house, e) {
        live++;
    }
    return live;
}

static inline entity zox_tst_homes_of(ecs* world, byte i) {
    return zox_get_link(world, zox_tst_homes_npc[i], HomeLink);
}

// each a step along its way, if it's on one. One sent home that isn't strolls off
static void zox_tst_homes_walk(ecs* world) {
    for (byte i = 0; i < zox_tst_homes_villagers; i++) {
        const entity e = zox_tst_homes_npc[i];
        if (!zox_valid(e)) {
            continue;
        }
        const byte goes = zox_getv(e, Behaviour) == zox_behaviour_path, night = zox_tst_homes_stage == 4 || zox_tst_homes_stage == 5;
        zox_tst_homes_ways[i] += night && goes && !zox_tst_homes_going[i];
        zox_tst_homes_going[i] = goes;
        if (!goes) {
            if (night && zox_has(e, PathGoal) && zox_getv(e, Behaviour) == zox_behaviour_wander) {
                zox_setv(e, Position3D, float3_add(zox_getv(e, Position3D), (float3) { 0.05f, 0, 0 }));
            }
            continue;
        }
        float3 at = zox_getv(e, Position3D), way = float3_sub(zox_getv(e, TargetPosition), at);
        way.y = 0;
        zox_setv(e, Position3D, float3_add(at, float3_scale(float3_normalize(way), 0.1f)));
    }
}

static byte zox_tst_homes_ready(ecs* world) {
    zox_tst_progress(zox_tst_homes_stage * 100000 + (int) (zox_tst_homes_time * 10000));
    if (zox_tst_homes_stage) {
        zox_tst_homes_walk(world);
    }
    const entity* houses = zox_tst_homes_house;
    switch (zox_tst_homes_stage) {
        case 0:
            zox_tst_homes_begin(world);
            break;
        case 1:
            zox_tst_waiting = "the first villager's house";
            if (!zox_valid(zox_tst_homes_of(world, 0))) {
                return 0;
            }
            zox_tst_check(zox_tst_homes_of(world, 0) == houses[0], "it doesn't live in the closest house that's free");
            for (byte i = 1; i < zox_tst_homes_villagers; i++) {
                zox_tst_homes_npc[i] = zox_tst_homes_villager(world, zox_tst_homes_at[i]);
            }
            zox_tst_homes_kept = zox_tst_homes_villager(world, (float2) { 20.5f, 1.5f });
            npc_keep(world, zox_tst_homes_kept);
            break;
        case 2:
            zox_tst_waiting = "a bed each";
            if (zox_tst_homes_live(world, houses[1]) != 2) {
                return 0;
            }
            for (byte i = 0; i < zox_tst_homes_villagers; i++) {
                if (!zox_valid(zox_tst_homes_of(world, i))) {
                    zox_set_link(world, zox_tst_homes_npc[i], HomeLink, houses[0]);
                }
            }
            break;
        case 3:
            zox_tst_waiting = "the one too many out of the full house";
            if (zox_tst_homes_live(world, houses[0]) != 1) {
                return 0;
            }
            zox_tst_check(zox_tst_homes_of(world, 0) == houses[0], "the first there lost its bed");
            // talked to
            zox_setv(zox_tst_homes_npc[0], Behaviour, zox_behaviour_follow);
            zox_tst_homes_clock(world, 0.72f);
            break;
        case 4: {
            zox_tst_waiting = "those with a home off to it";
            const float light = zox_tst_homes_light(world);
            byte off = 0;
            for (byte i = 0; i < zox_tst_homes_villagers; i++) {
                const entity e = zox_tst_homes_npc[i];
                zox_tst_check(light < 0.75f || !zox_has(e, PathGoal), "it's off home by day, at [%.2f]", light);
                off += zox_has(e, Stays);
            }
            if (light < 0.55f && zox_tst_homes_nights < 0) {
                zox_tst_homes_nights = 0;
                for (entity e = 1; e <= 100; e++) {
                    zox_tst_homes_nights += npc_is_night(world, e, zox_tst_homes_terrain);
                }
                zox_tst_check(zox_tst_homes_nights > 25 && zox_tst_homes_nights < 75, "half way into dusk it's night to [%i] of 100, not about half",
                    zox_tst_homes_nights);
            }
            if (zox_tst_homes_time < 0.8f) {
                zox_tst_homes_clock(world, zox_tst_homes_time + 0.00002f);
                return 0;
            }
            if (off < 2) {
                return 0;
            }
            zox_tst_check(!zox_has(zox_tst_homes_npc[0], PathGoal), "one talked to is off home");
            unfollow(world, zox_tst_homes_npc[0]);
            break;
        }
        case 5: {
            zox_tst_waiting = "the one talked to home too";
            if (!zox_has(zox_tst_homes_npc[0], Stays)) {
                return 0;
            }
            int homeless = 0;
            entity stood = 0;
            for (byte i = 0; i < zox_tst_homes_villagers; i++) {
                const entity e = zox_tst_homes_npc[i], house = zox_tst_homes_of(world, i);
                if (!zox_valid(house)) {
                    homeless++;
                    zox_tst_check(!zox_has(e, PathGoal) && !zox_has(e, Stays), "the homeless one's off home");
                    continue;
                }
                zox_tst_check(zox_tst_homes_ways[i] == 1, "it was sent home [%i] times", zox_tst_homes_ways[i]);
                const TownHome h = town_home(world, house);
                const float3 at = zox_getv(e, Position3D);
                zox_tst_check(home_holds(&h, real_position_to_block_position(at, 1)), "it stays at [%.1f %.1f], not in its house", at.x, at.z);
                if (house == houses[1]) {
                    zox_tst_check(!stood || float3_distance(at, zox_getv(stood, Position3D)) > 2, "two stay by one bed");
                    stood = e;
                }
            }
            zox_tst_check(homeless == 1, "[%i] of them are homeless, not 1", homeless);
            zox_tst_check(!zox_is_linked_any(world, zox_tst_homes_hill, HomeLink), "one on a smooth terrain has a home");
            zox_tst_check(!zox_tst_homes_live(world, houses[2]), "someone lives in the player's house");
            zox_tst_check(!zox_has(zox_tst_homes_kept, PathGoal) && !zox_is_linked_any(world, zox_tst_homes_kept, HomeLink), "a kept one has a home here");
            zox_tst_homes_clock(world, 0.4f);
            break;
        }
        case 6: {
            zox_tst_waiting = "all out again";
            byte out = 1;
            for (byte i = 0; i < zox_tst_homes_villagers; i++) {
                const entity e = zox_tst_homes_npc[i];
                const float3 off = float3_sub(zox_getv(e, Position3D), zox_tst_homes_stand(zox_tst_homes_at[i]));
                out &= !zox_has(e, Stays) && !zox_has(e, PathWaypoints) && fabsf(off.x) < 1 && fabsf(off.z) < 1;
            }
            return out;
        }
    }
    zox_tst_homes_stage++;
    return 0;
}

static void zox_tst_homes_check(ecs* world) {
    for (byte i = 0; i < zox_tst_homes_villagers; i++) {
        zox_delete(zox_tst_homes_npc[i]);
    }
    zox_delete(zox_tst_homes_kept);
    zox_delete(zox_tst_homes_hill);
    zox_delete(zox_tst_homes_smooth);
    zox_delete(zox_tst_homes_player);
    zox_delete(zox_tst_homes_town);
    for (byte i = 0; i < 2; i++) {
        zox_delete(zox_tst_homes_chunk[i]);
    }
    zox_delete(zox_tst_homes_terrain);
    zox_delete(zox_tst_homes_realm);
}
