// a player's character over a game (doc/modules/characters.md): where it starts, its spawn, respawn, end and journal
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "ins/walker.c"
#include "sys/_.c"
#include "eve/_.c"

void import_player_characters(ecs* world) {
    zox_module(player_characters);
    zox_components_player_characters(world);
    zox_systems_player_characters(world);
    zox_events_player_characters(world);
}
