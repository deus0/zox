// the character a player acts with (attacks, uses), 0 while it can't: playing, its own eyes or the orbit camera's
//  - playing dead it can still use play dead again (actions/sys/activate.c)
static entity player3_acts_with(ecs* world, entity player) {
    const entity character = zox_get_link(world, player, CharacterLink);
    const entity camera = zox_get_link(world, player, CameraLink);
    if (zox_getv(player, PlayerState) != zox_player_state_playing || !zox_valid(character) || !zox_has(character, Character3) ||
        !zox_valid(camera) || (zox_has(character, DisableMovement) && !zox_has(character, PlayingDead)))
    {
        return 0;
    }
    const byte mode = zox_getv(camera, CameraState);
    return mode == zox_camera_state_first_person || mode == zox_camera_state_third_person ? character : 0;
}
