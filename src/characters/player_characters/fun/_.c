#include "streamer.c"

// what its journal needs last: its home from its player, and its place (physics moves it without telling)
//  - as a game starts saving (the game's leave), and as it unloads (a respawn)
void character_journal_last_state(ecs* world, entity character) {
    const entity player = zox_get_link(world, character, PlayerLink);
    if (zox_valid(player) && zox_has(player, HomePosition)) {
        zox_setv(character, HomePosition, zox_getv(player, HomePosition));
    } else if (zox_has(character, HomePosition)) {
        zox_remove(character, HomePosition);
    }
    if (zox_has(character, Position2)) {
        zox_modified(character, Position2);
        zox_modified(character, Rotation2);
        return;
    }
    zox_modified(character, Position3D);
    zox_modified(character, Rotation3D);
}
