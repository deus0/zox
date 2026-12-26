// shakes a player's gamepad, while it plays on one and the Vibration setting is on: its Rumble set, what runs the device
//  shakes it (apps/sdl inputs). One at a time, the last asked for
void rumble_player(ecs* world, entity player, Rumble rumble) {
    if (!gamepad_vibration || !zox_valid(player) || !zox_has(player, DeviceMode) || zox_getv(player, DeviceMode) != zox_device_mode_gamepad) {
        return;
    }
    const entity gamepad = zox_get_link(world, player, GamepadLink);
    if (zox_valid(gamepad)) {
        zox_set_data(gamepad, Rumble, rumble);
    }
}
