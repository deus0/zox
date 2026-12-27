#include "start.c"
#include "end.c"

// the player's state changed (its core Dirty): a game starts or ends for it
static void player_character_state_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        player_state_game_begin(world, e, state->value);
        player_state_game_end(world, e, state->value);
    }
}

void zox_events_player_characters(ecs* world) {
    zox_on_add(player_character_state_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}
