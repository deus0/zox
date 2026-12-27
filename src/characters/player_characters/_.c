// a player's character over a game: where it starts, its spawn, respawn and journal
#include "com/_.c"
#include "sys/_.c"

void import_player_characters(ecs* world) {
    zox_module(player_characters);
    zox_components_player_characters(world);
    zox_systems_player_characters(world);
}
