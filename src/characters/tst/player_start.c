// tst: player_start, a new game's player asks where it starts, then starts where it's told (player_start_system)
//  - bare: a player new to its game, a camera, a realm and its terrain
//  - asks once (SpawnPlaceAsked) and waits; given a SpawnPosition its camera's there, streaming its land, it's starting and
//    the place is used up
//  - run: bash bsh/tst.sh player_start
static void zox_tst_player_start_check(ecs* world) {
    const entity game = zox_new(), realm = zox_new(), terrain = zox_new(), camera = zox_new(), player = zox_new();
    zox_set_link(world, game, RealmLink, realm);
    zox_set_link(world, realm, TerrainLink, terrain);
    TerrainSpawnQueue queue = { 0 };
    zox_set_ptr(terrain, TerrainSpawnQueue, queue);
    zox_setv(camera, Position3D, float3_zero);
    zox_setv(camera, StreamerLevel, stream_level_region);
    zox_set_parent(world, player, game);
    zox_set_link(world, player, CameraLink, camera);
    zox_setv(player, PlayerState, zox_player_state_new);
    zox_setv(player, PlayerStateDirty, zox_dirty_none);
    zox_add(player, Player3);

    zox_run(world, zox_id(player_start_system));
    zox_tst_check(zox_has(player, SpawnPlaceAsked) && zox_getv(player, PlayerState) == zox_player_state_new,
        "new, it didn't ask where it starts and wait");
    zox_remove(player, SpawnPlaceAsked);
    zox_setv(player, SpawnPosition, ((float3) { 5, 6, 7 }));
    zox_run(world, zox_id(player_start_system));
    zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_starting && !zox_has(player, SpawnPosition),
        "given its place it's in state [%i], its place still there [%i]", zox_getv(player, PlayerState), zox_has(player, SpawnPosition));
    zox_tst_check(float3_equals(zox_getv(camera, Position3D), ((float3) { 5, 6, 7 })) && zox_getv(camera, StreamerLevel) == stream_level_tunk &&
        zox_has(camera, StreamDirty), "its camera didn't go there and stream its land");
    const entity made[] = { player, camera, terrain, realm, game };
    for (uint i = 0; i < sizeof(made) / sizeof(*made); i++) {
        zox_delete(made[i]);
    }
}
