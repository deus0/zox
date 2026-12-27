void set_player_camera_mode(ecs* world, entity player, byte mode);     // sys/cameras.c

// a character's first play opens the game's camera mode (a new game, continued, a respawn, coop's second): its camera
//  isn't on it yet (CameraTarget). Back from a pause or a dialogue it is, and keeps the mode the player picked
//  - playing, not as play begins: its body and crosshair are there by then. A headset's view stays as xr set it
//  - a game with no mode of its own (zox_game_camera_mode 0) is left as it is
void player_state_camera(ecs* world, entity player, byte state) {
    const entity camera = zox_get_link(world, player, CameraLink);
    if (state != zox_player_state_playing || !zox_game_camera_mode || zox_xr_active || !zox_valid(camera)) {
        return;
    }
    if (zox_get_link(world, camera, CameraTarget) != zox_get_link(world, player, CharacterLink)) {
        set_player_camera_mode(world, player, zox_game_camera_mode);
    }
}
