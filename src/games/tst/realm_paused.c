// tst: realm_paused, a paused realm gives no time to what is on it, and it runs on from there as it plays
//  - a bare game, its realm, a terrain on the realm's clock and a body on the terrain's (timing/sys/clock.c)
//  - run: bash bsh/tst.sh realm_paused
static double zox_tst_rpd_step(ecs* world, entity game, entity body, byte state) {
    const double from = zox_getv(body, ClockTime);
    game_realm_clock(world, game, state, 0);
    zox_run(world, zox_id(clock_system));
    return zox_getv(body, ClockTime) - from;
}

static void zox_tst_realm_paused_check(ecs* world) {
    const entity realm = zox_new(), terrain = zox_new(), game = zox_new(), body = zox_new();
    const double delta = zox_delta_time;
    zox_delta_time = 0.01;
    zox_setv(realm, ClockScale, 1);
    zox_set_link(world, game, RealmLink, realm);
    zox_set_link(world, terrain, ClockLink, realm);
    zox_set_link(world, body, ClockLink, terrain);
    zox_setv(body, ClockTime, 0);
    zox_setv(body, ClockDelta, 0);
    const double played = zox_tst_rpd_step(world, game, body, zox_game_state_playing);
    const double paused = zox_tst_rpd_step(world, game, body, zox_game_state_paused);
    zox_tst_check(played > 0, "playing, the body's time went on by [%f]", played);
    zox_tst_check(paused == 0 && zox_getv(body, ClockDelta) == 0, "paused, its time went on by [%f], its delta [%f]", paused, zox_getv(body, ClockDelta));
    const double resumed = zox_tst_rpd_step(world, game, body, zox_game_state_playing);
    zox_tst_check(resumed > 0, "resumed, its time went on by [%f]", resumed);
    zox_delta_time = delta;
    zox_delete(body);
    zox_delete(terrain);
    zox_delete(game);
    zox_delete(realm);
}
