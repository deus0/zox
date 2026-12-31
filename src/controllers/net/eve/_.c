// its host is gone and this one hosts the room (networking/fun/takeover.c): all that lives in it is run here now
void net_realm_here_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity realm = zox_get_parent(world, it->entities[i]);
        if (zox_valid(realm) && zox_has(realm, RunElsewhere)) {
            zox_remove(realm, RunElsewhere);
        }
    }
}

// the game's end: a joined player's own seed and spawn go (its next game is its own)
void game_state_controllers_net_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GameState, state);
        if (state->value != zox_game_state_the_end) {
            continue;
        }
        for (int j = 0; j < players_playing; j++) {
            const entity player = zox_players[j];
            if (zox_valid(player) && zox_has(player, SpawnPosition)) {
                zox_remove(player, SpawnPosition);
            }
            if (zox_valid(player) && zox_has(player, Seed)) {
                zox_remove(player, Seed);
            }
        }
    }
}

void zox_events_controllersnet(ecs* world) {
    zox_on_add(net_realm_here_event, [none] networking.NetRoom);
    zox_on_add(game_state_controllers_net_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
