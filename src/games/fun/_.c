#include "game_events.c"
#include "realm.c"

static inline entity get_player_game(ecs* world, const entity player) {
    return zox_get_link(world, player, GameLink);
}

/*void dispose_games(ecs* world, void *ctx) {
    (void) world;
    (void) ctx;
    dispose_events_games();
}*/

// paused or saving, the realm's clock stops (its ClockScale 0), all under it with it (timing/sys/clock.c); playing it runs again
//  - not one others go by (keeps: its KeepsTime, in a room): the pause menu is over a world that goes on, its player's character in it
static void game_realm_clock(ecs* world, entity game, byte state, byte keeps) {
    const entity realm = zox_get_link(world, game, RealmLink);
    if (!zox_valid(realm) || !zox_has(realm, ClockScale)) {
        return;
    }
    if (state == zox_game_state_paused || state == zox_game_state_saving) {
        zox_setv(realm, ClockScale, keeps);
    } else if (state == zox_game_state_playing) {
        zox_setv(realm, ClockScale, 1);
    }
}

// a load is done, the game about to play: the tables it left empty go
void game_state_empty_tables(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GameState, state);
        if (state->value == zox_game_load_end) {
            delete_empty_tables(world);
        }
    }
}

// the game paused or plays (its core Dirty): its realm's clock stops or runs
void game_state_realm_clock(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        const entity realm = zox_get_link(world, e, RealmLink);
        game_realm_clock(world, e, state->value, zox_valid(realm) && zox_has(realm, KeepsTime));
    }
}
