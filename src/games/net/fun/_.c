// A room taken over is a realm to keep (networking/fun/takeover.c): it ran without a folder, as a client's does, and gets one
//  - <saves>/<seed>_<room id>, never the player's own of that seed. The same room taken over again goes on in it
//  - each module that saves begins there itself (FolderBegun). It's written for as long as the realm is here, another hosting it again or not
static byte net_room_folder(lint seed, uint room, FolderPath* path) {
    char saves[max_path_characters];
    get_save_directory(game_name, saves, sizeof(saves));
    const int length = snprintf(path->value, sizeof(path->value), "%s" character_slash "%lld_%u", saves, (long long) seed, room);
    return length > 0 && (size_t) length < sizeof(path->value) && zox_mkdirs(path->value);
}

static byte net_room_keep(ecs* world, entity room, entity realm) {
    if (zox_get(realm, FolderPath)->value[0]) {
        return 1;       // taken over before, and given back
    }
    FolderPath path = { 0 };
    const lint seed = zox_getv(realm, Seed);
    if (!net_room_folder(seed, zox_getv(room, NetRoomId), &path)) {
        return 0;
    }
    RealmInfo info;
    load_realm_info(path.value, &info);     // how long it was played before
    info.seed = (uint) seed;
    info.last = (int64_t) time(NULL);
    info.time = zox_has(realm, ClockTime) ? zox_getv(realm, ClockTime) : 0;
    info.height = realm_world_height(world, realm);
    info.block_trees = zox_has(realm, WorldBlockTrees);
    info.taken = 1;
    if (zox_has(room, ZoxName) && zox_get(room, ZoxName)->value[0]) {
        snprintf(info.name, sizeof(info.name), "%s", zox_get(room, ZoxName)->value);
    } else {
        realm_default_name(info.seed, info.name, sizeof(info.name));
    }
    if (!save_realm_info(path.value, &info)) {
        return 0;
    }
    realm_played_since = zox_current_time;
    zox_set_ptr(realm, FolderPath, path);
    zox_add(realm, FolderBegun);
    zox_log("[net] the room's realm is saved to [%s] from now", path.value);
    return 1;
}

// whether a player has a game that isn't playing yet, or any more. The pause menu is over one that goes on (KeepsTime)
static byte net_player_loading(ecs* world, entity player) {
    const entity game = zox_valid(player) ? zox_get_link(world, player, GameLink) : 0;
    const byte state = zox_valid(game) && zox_has(game, GameState) ? zox_getv(game, GameState) : zox_game_state_playing;
    return state != zox_game_state_playing && state != zox_game_state_paused;
}
