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

// a game starts saving (its core Dirty): its players' characters get their last state written with the rest
static void character_game_saving_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        if (state->value != zox_game_state_saving) {
            continue;
        }
        iter players = zox_children(world, e);
        while (zox_children_next(players)) {
            for (int j = 0; j < players.count; j++) {
                const entity character = zox_has(players.entities[j], Player) ?
                    zox_get_link(world, players.entities[j], CharacterLink) : 0;
                if (zox_valid(character) && !zox_is_disabled(character)) {
                    character_journal_last_state(world, character);
                }
            }
        }
    }
}

void zox_events_player_characters(ecs* world) {
    zox_on_add(character_game_saving_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(player_character_state_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}
