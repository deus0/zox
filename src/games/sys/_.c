#include "state.c"

void zox_systems_games(ecs* world) {
    // main thread: the clean deletes the realm; a change adds the core Dirty, observers react (gam/*/eve, huds, ...)
    //  - each player's state reads this one by its value, a tag for its work would free it (doc/todo/refactors.md)
    zox_system_1(
        game_state_system,
        zoxp_spawn,
        [out] games.GameState,
        [out] games.GameStateTarget,
        [out] games.LastGameState,
        [out] games.GameStateWait,
        [out] games.GameStateTime,
        [none] games.Game
    );
    zox_on_add(game_state_realm_clock, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(game_state_empty_tables, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
