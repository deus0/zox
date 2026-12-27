// tst: town_start, where a player who asks starts (town_start_system) on bare entities: a realm, its terrain, a region of
//  two towns, one with two homes
//  - no answer while the region generates; then the ask's gone and it's by a bed of a home, its respawn too
//  - local coop's second in the same town, by the other home's bed
//  - towns off: at the middle, no respawn of its own
//  - run: bash bsh/tst.sh town_start
static entity zox_tst_ts_player(ecs* world, entity game) {
    const entity e = zox_new();
    zox_set_parent(world, e, game);
    zox_add(e, SpawnPlaceAsked);
    return e;
}

static byte zox_tst_ts_by_bed(ecs* world, entity player, entity home) {
    if (!zox_has(player, SpawnPosition) || !zox_has(player, HomePosition)) {
        return 0;
    }
    const float3 bed = home_bed_respawn(world, home, 1, zox_getv(prefab_character3_player, Bounds3D).y);
    const TownHome h = town_home(world, home);
    return float3_equals(zox_getv(player, HomePosition), bed) &&
        int3_equals(real_position_to_block_position(zox_getv(player, SpawnPosition), 1), home_bed_stand_block(&h));
}

static void zox_tst_town_start_check(ecs* world) {
    const entity game = zox_new(), realm = zox_new(), terrain = zox_new(), region = zox_new(), camera = zox_new();
    zox_set_link(world, game, RealmLink, realm);
    zox_setv(realm, Seed, 7);
    zox_set_link(world, realm, TerrainLink, terrain);
    zox_setv(terrain, BlockScale, 1);
    zox_set_parent(world, region, terrain);
    zox_add(region, Region);
    zox_add(region, Generating);
    // the closest to the first player's camera has the homes
    const entity bare = spawn_town(world, prefab_town, region, 7, (int2) { 400, 8 }, (byte2) { 32, 32 }, 2, 1);
    const entity town = spawn_town(world, prefab_town, region, 8, (int2) { 8, 8 }, (byte2) { 32, 32 }, 2, 1);
    zox_setv(bare, GenerateTown, 0);
    zox_setv(town, GenerateTown, 0);
    entity homes[2];
    for (int i = 0; i < 2; i++) {
        homes[i] = spawn_home(world, prefab_home, town, 666, (int2) { 4 + i * 8, 4 }, (byte2) { 6, 6 }, home_floor_level(20), 0);
    }
    const entity player = zox_tst_ts_player(world, game), second = zox_tst_ts_player(world, game);
    zox_setv(camera, Position3D, float3_zero);
    zox_set_link(world, player, CameraLink, camera);
    const byte playing = players_playing;
    const entity first_was = zox_players[0], second_was = zox_players[1];
    players_playing = 2;
    zox_players[0] = player;
    zox_players[1] = second;

    zox_remove(player, SpawnPlaceAsked);    // it loaded its game, the second asks
    zox_run(world, zox_id(town_start_system));
    zox_tst_check(zox_has(second, SpawnPlaceAsked) && !zox_has(second, SpawnPosition), "answered while the region generates");
    zox_remove(region, Generating);
    zox_run(world, zox_id(town_start_system));
    zox_tst_check(!zox_has(second, SpawnPlaceAsked) && zox_tst_ts_by_bed(world, second, homes[1]),
        "the second isn't by the bed of its own home in the town closest to the first");
    zox_tst_check(zox_get_link(world, terrain, TownLink) == town, "the terrain isn't linked to the town picked");
    zox_add(player, SpawnPlaceAsked);
    zox_run(world, zox_id(town_start_system));
    zox_tst_check(zox_tst_ts_by_bed(world, player, homes[0]), "the first isn't by the bed of the first home there");

    const byte disabled = zox_disable_towns;
    zox_disable_towns = 1;
    zox_add(player, SpawnPlaceAsked);
    zox_run(world, zox_id(town_start_system));
    const float3 at = zox_getv(player, SpawnPosition);
    zox_tst_check(!zox_has(player, HomePosition) && at.x < 1 && at.z < 1, "with no towns it starts at [%.1f %.1f], a respawn [%i]", at.x, at.z,
        zox_has(player, HomePosition));
    zox_disable_towns = disabled;
    zox_players[0] = first_was;
    zox_players[1] = second_was;
    players_playing = playing;
    const entity made[] = { player, second, camera, bare, town, region, terrain, realm, game };
    for (uint i = 0; i < sizeof(made) / sizeof(*made); i++) {
        zox_delete(made[i]);
    }
}
