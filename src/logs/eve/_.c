// a line added: the oldest past game_log_max go
static void game_log_entry_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const ordered_children entries = zox_get_ordered_children(world, zox_get_parent(world, it->entities[i]));
        for (int j = 0; j < entries.length - game_log_max; j++) {
            zox_delete(entries.value[j]);
        }
    }
}

// a player's character given its camera, playing: it has a log
static void game_log_character_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_get_child_by_id(world, e, zox_id(GameLog))) {
            spawn_game_log(world, e, zox_get_link(world, e, PlayerLink));
        }
    }
}

// a body goes for its player's respawn: its log waits for the next (the game over, it goes with it)
static void game_log_respawn_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_get_link(world, e, PlayerLink);
        if (zox_valid(player) && zox_has(player, PlayerState) && zox_getv(player, PlayerState) == zox_player_state_respawn) {
            game_log_keep(world, e, player);
        }
    }
}

void zox_events_game_log(ecs* world) {
    zox_on_add(game_log_entry_event, [none] logs.GameLogEntry);
    zox_on_add(game_log_character_event, [none] (cameras.CameraLink, *), [none] players.PlayerCharacter);
    zox_on_add(game_log_respawn_event, [none] player_characters.CharacterJournalUnload);
}
