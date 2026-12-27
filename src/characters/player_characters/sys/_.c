#include "start.c"

void zox_systems_player_characters(ecs* world) {
    zox_system(
        player_start_system,
        zoxp_update,
        [out] players.PlayerState,
        [out] players.PlayerStateDirty,
        [none] players.Player3,
        [none] !player_characters.SpawnPlaceAsked
    );
}
