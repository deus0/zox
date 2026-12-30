// a player's character an npc2 can go for: on its ground and played, so none is while it's paused
byte is_npc2_prey(ecs* world, entity character) {
    const entity player = zox_valid(character) ? zox_get_link(world, character, PlayerLink) : 0;
    return zox_valid(player) && zox_has(character, LastPosition2) && zox_getv(player, PlayerState) == zox_player_state_playing;
}

// all of them, returns how many
int get_npc2_prey(ecs* world, entity prey[max_players]) {
    int count = 0;
    for (int i = 0; i < players_playing; i++) {
        const entity character = zox_valid(zox_players[i]) ? zox_get_link(world, zox_players[i], CharacterLink) : 0;
        if (is_npc2_prey(world, character)) {
            prey[count++] = character;
        }
    }
    return count;
}
