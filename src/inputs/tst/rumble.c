// tst: player_rumble, a player's gamepad is shaken (rumble_player) only while it plays on it with the setting on
//  - run: bash bsh/tst.sh player_rumble
static byte zox_tst_player_rumble_ready(ecs* world) {
    (void) world;
    return 1;
}

static byte zox_tst_rumble_reaches(ecs* world, entity player, entity gamepad) {
    const Rumble rumble = { 0.25f, 0.75f, 0.1f };
    zox_remove(gamepad, Rumble);
    rumble_player(world, player, rumble);
    return zox_has(gamepad, Rumble) && zox_get(gamepad, Rumble)->low == rumble.low && zox_get(gamepad, Rumble)->high == rumble.high &&
        zox_get(gamepad, Rumble)->seconds == rumble.seconds;
}

static void zox_tst_player_rumble_check(ecs* world) {
    const entity player = zox_new(), gamepad = zox_new();
    const byte setting = gamepad_vibration;
    gamepad_vibration = 1;
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    zox_tst_check(!zox_tst_rumble_reaches(world, player, gamepad), "a gamepad that isn't the player's shook");
    zox_link(world, player, GamepadLink, gamepad);
    zox_tst_check(zox_tst_rumble_reaches(world, player, gamepad), "the player's gamepad didn't shake");
    zox_setv(player, DeviceMode, zox_device_mode_keyboardmouse);
    zox_tst_check(!zox_tst_rumble_reaches(world, player, gamepad), "it shook while the player's on the keyboard");
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    gamepad_vibration = 0;
    zox_tst_check(!zox_tst_rumble_reaches(world, player, gamepad), "it shook with the setting off");
    gamepad_vibration = setting;
    zox_delete(player);
    zox_delete(gamepad);
}
