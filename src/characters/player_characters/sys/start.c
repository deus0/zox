// a realm's textures all made: a player's kept out till then
static byte realm_textures_ready(ecs* world, entity realm) {
    byte ready = 1;
    zox_each_child(world, realm, zox_id(Texture), texture) {
        ready &= !texture_generating(world, texture);
    }
    return ready;
}

// local coop: the others wait for the first to have its place, or to load, they start by it
static byte first_player_placed(ecs* world, entity player) {
    const entity first = get_player_index(player) ? zox_players[0] : 0;
    const byte state = zox_valid(first) ? zox_getv(first, PlayerState) : zox_player_state_playing;
    return state != zox_player_state_loading && state != zox_player_state_new;
}

// a new game's player asks where it starts (SpawnPlaceAsked: a town's home, towns), or was given a place (joining a room,
//  its host's). There its camera goes, its land streams in and its character spawns
void player_start_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PlayerState);
    zox_sys_out(PlayerStateDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PlayerState, state);
        zox_sys_o(PlayerStateDirty, dirty);
        // once observers saw it new (its Dirty, applied this frame): placed sooner, they saw starting twice
        if (state->value != zox_player_state_new || dirty->value == zox_dirty_trigger || dirty->value == zox_dirty_active) {
            continue;
        }
        const entity camera = zox_get_link(world, e, CameraLink);
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        const entity terrain = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
        if (!zox_valid(camera) || !zox_valid(terrain)) {
            zox_loge("[player_start_system] [%s] has no camera or terrain", zox_getn(e));
            continue;
        }
        if (!realm_textures_ready(world, realm) || !first_player_placed(world, e)) {
            continue;
        }
        if (!zox_has(e, SpawnPosition)) {
            zox_add(e, SpawnPlaceAsked);
            continue;
        }
        zox_setv(camera, Position3D, zox_getv(e, SpawnPosition));
        zox_setv(camera, StreamerLevel, stream_level_tunk);
        zox_remove(e, SpawnPosition);
        state->value = zox_player_state_starting;
        dirty->value = zox_dirty_trigger;
        zox_add(e, Dirty);
        // the queue's from where the cameras were: each player's land is queued again
        clear_TerrainSpawnQueue(zox_getm(terrain, TerrainSpawnQueue));
        streamer_restream(world, camera);
        for (int j = 0; j < players_playing; j++) {
            const entity other = zox_get_link(world, zox_players[j], CameraLink);
            if (zox_valid(other) && other != camera && zox_has(other, Streamer)) {
                streamer_restream(world, other);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(player_start_system);
