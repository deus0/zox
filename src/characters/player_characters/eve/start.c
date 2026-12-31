void player_state_game_begin(
    ecs* world,
    entity player,
    byte state)
{
    byte dbg_log = 0;
    // the voxel terrain's start: its players only (Player3)
    if (state != zox_player_state_loading || !zox_has(player, Player3)) {
        return;
    }
    entity camera = player_streamer(world, player);
#ifdef zox_safety_checks
    if (!zox_valid(camera)) {
        zox_loge("Player has no Camera");
        return;
    }
#endif
    entity game = zox_get_parent(world, player);
#ifdef zox_safety_checks
    if (!zox_valid(game)) {
        zox_loge("Player [%s] has invalid Game.",
            zox_getn(player));
        return;
    }
#endif
    entity realm = zox_get_link(world, game, RealmLink);
#ifdef zox_safety_checks
    if (!zox_valid(realm)) {
        zox_loge("Game [%s] has invalid Realm.",
            zox_getn(game));
        return;
    }
    if (!zox_has(realm, FolderPath)) {
        zox_loge("Realm [%s] has invalid Components.",
            zox_getn(realm));
        return;
    }
#endif
    entity terrain = zox_get_link(world, realm, TerrainLink);
#ifdef zox_safety_checks
    if (!zox_valid(terrain)) {
        return;
    }
#endif
    const FolderPath* path = zox_get(realm, FolderPath);
    char name[32];
    // a continued game: its journal loads at the save phase (sys/journal.c), the camera moves to it then
    if (has_save_game_file(path->value, get_player_journal_file(player, name, sizeof(name)))) {
        zox_add(player, CharacterJournalLoad);
        zox_setv(camera, StreamerLevel, stream_level_tunk);
        zox_add(terrain, Loading);
        return;
    }
    float3 position;
    float3 spawn_euler;
    float4 spawn_rotation;
    byte is_new_game = !has_save_game_file(path->value, get_player_save_file(player, name, sizeof(name)));
    if (is_new_game) {
        // NOTE: Loads first regions in terrain
        position = (float3) { 8, 8.5f, 8 };
        spawn_euler = float3_zero;
        spawn_rotation = quaternion_identity;
        zox_setv(player, PlayerStateTarget, zox_player_state_new);   // in its Dirty observer: applied next frame
        // Regions / Towns only
        zox_setv(camera, StreamerLevel, stream_level_region);
    } else {
        // an older realm's player.dat: its character spawns there, then binds a journal (migrated)
        load_character_player(
            world,
            realm,
            player,
            &position,
            &spawn_euler,
            &spawn_rotation);
        zox_setv(camera, StreamerLevel, stream_level_tunk);
    }
    // Flag terrain as loading
    zox_add(terrain, Loading);
    game_start_camera_at(world, camera, terrain, position, spawn_euler, spawn_rotation);
    if (dbg_log) {
        zox_log("zox_player_state_new: [%s] on [%s] - new game [%i]",
            zox_getn(player),
            zox_getn(terrain),
            is_new_game);
    }
}
