#include "game.c"
#include "state.c"

void zox_systems_players(ecs* world) {
    zox_system(
        player_state_system,
        zoxp_update,
        [out] players.PlayerState,
        [out] players.PlayerStateDirty,
        [out] players.PlayerStateTimer,
        [in] ?players.PlayerStateTarget,
        [none] players.Player
    );
}
