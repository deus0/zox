// tst: boots, the program built (a game or a sample, zox_tst_game) starts: its shaders are ready and so its screen, if
//  it has one, and what it spawns then, with no errors logged
//  - run: bash bsh/tst.sh boots, each sample: bash bsh/tests/samples.sh
static byte zox_tst_boots_ready(ecs* world) {
    zox_tst_waiting = "the shaders";
    return zox_valid(main_app) && zox_has(main_app, ShadersReady);
}

static void zox_tst_boots_check(ecs* world) {
    const entity player = zox_players[0];
    const byte screen = zox_valid(player) && zox_valid(zox_get_link(world, player, CanvasLink));
    zox_tst_check(zox_has(main_app, ScreenReady) == screen, "a canvas [%i], its screen isn't ready", screen);
    zox_tst_check(!zox_log_errors_count, "[%u] errors logged as it started", zox_log_errors_count);
}
