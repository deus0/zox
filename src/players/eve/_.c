// a player's state picks its input map: gameplay's playing, the menus' paused, a dialogue's talking,
//  in any other (dead, loading) only the ones always on
void player_input_map_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        set_input_map(world, e, zox_id(MapGameplay), state->value == zox_player_state_playing);
        set_input_map(world, e, zox_id(MapMenus), state->value == zox_player_state_paused);
        set_input_map(world, e, zox_id(MapDialogue),
            state->value == zox_player_state_dialogue_begin || state->value == zox_player_state_dialogue_active);
    }
}

static void players_boot_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity app = it->entities[i];
        on_boot_players(world, app);
        zox_add(app, PlayersReady);
    }
}

void zox_events_players(ecs* world) {
    zox_on_add(players_boot_event, [none] core.Booted);
    zox_on_add(
        player_game_state_event,
        [in] games.GameState,
        [in] games.LastGameState,
        [none] games.Game,
        [none] core.Dirty
    );
    zox_on_add(player_input_map_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}
