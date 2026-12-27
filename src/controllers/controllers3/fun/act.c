// the character a player plays, 0 while its inputs do nothing: not playing, it held still
//  - playing dead it's held still but still plays: moving gets it up (skills/sys/play_dead.c), as play dead again does
static entity player3_plays(ecs* world, entity player) {
    const entity character = zox_get_link(world, player, CharacterLink);
    return zox_getv(player, PlayerState) == zox_player_state_playing && zox_valid(character) && zox_has(character, Character3) &&
        (!zox_has(character, DisableMovement) || zox_has(character, PlayingDead)) ? character : 0;
}

// the character a player acts with (attacks, uses): by its own eyes or the orbit camera's
static entity player3_acts_with(ecs* world, entity player) {
    const entity character = player3_plays(world, player);
    const entity camera = zox_get_link(world, player, CameraLink);
    const byte mode = zox_valid(camera) ? zox_getv(camera, CameraState) : zox_camera_state_free;
    return mode == zox_camera_state_first_person || mode == zox_camera_state_third_person ? character : 0;
}

// what its character's camera is, its own eyes' if it has none
static byte player3_camera_mode(ecs* world, entity character) {
    const entity camera = zox_get_link(world, character, CameraLink);
    return zox_valid(camera) ? zox_getv(camera, CameraState) : zox_camera_state_first_person;
}

// the character a player walks: not one its ai does (Behaviour), nor with its camera free
static entity player3_walks(ecs* world, entity player) {
    const entity character = player3_plays(world, player);
    return character && zox_has(character, MoveDirection) && !zox_has(character, Behaviour) &&
        player3_camera_mode(world, character) != zox_camera_state_free ? character : 0;
}

// a headset walks without inertia (movement.c), at the one speed; flying it's as any other
static byte player3_xr_walks(ecs* world, entity character) {
    return zox_xr_active && !(zox_has(character, FlyMode) && zox_getv(character, FlyMode));
}

// the skeleton a player crouches by its inputs, 0 if none: a headset crouches by the player's own body (xr/fun/body.c)
static entity player3_crouches(ecs* world, entity player) {
    const entity character = zox_xr_active ? 0 : player3_walks(world, player);
    const entity skeleton = character ? get_skeleton(world, character) : 0;
    return zox_valid(skeleton) && zox_has(skeleton, CrouchState) ? skeleton : 0;
}
