// the 2D character a player plays, 0 while its inputs do nothing: not playing, it held still
entity player2_plays(ecs* world, entity player) {
    const entity character = zox_get_link(world, player, CharacterLink);
    return zox_getv(player, PlayerState) == zox_player_state_playing && zox_valid(character) &&
        zox_has(character, Character2D) && !zox_has(character, DisableMovement) ? character : 0;
}
