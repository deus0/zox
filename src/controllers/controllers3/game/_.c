#include "pause.c"

void zox_systems_controllers3_game(ecs *world) {
    zox_system(
        player_pause_system,
        zoxp_update,
        [in] players.PlayerStateDirty,
        [none] players.Player
    );
}
