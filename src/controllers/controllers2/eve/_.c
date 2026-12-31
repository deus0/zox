void zox_events_controllers2(ecs* world) {
    zox_on_add(player_game2_start_event, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
    zox_on_add(player_game2_end_event, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
}