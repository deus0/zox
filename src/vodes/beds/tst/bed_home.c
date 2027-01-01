// tst: bed_home, a bed slept in becomes where its character respawns (HomePosition), one's bed does not change another's
//  - run: bash bsh/tst.sh bed_home
static byte zox_tst_bhm_ready(ecs* world) {
    return zox_tst_ui_fixture_canvas(world) != 0;
}

static void zox_tst_bhm_check(ecs* world) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity a = zox_new();
    zox_setv(a, PlayerState, zox_player_state_paused);
    zox_link(world, a, CanvasLink, canvas);
    const entity b = zox_new();
    zox_setv(b, PlayerState, zox_player_state_paused);
    zox_link(world, b, CanvasLink, canvas);
    const entity sleeper_a = zox_tst_bed_sleeper(world, a);
    const entity sleeper_b = zox_tst_bed_sleeper(world, b);
    character_sleep(world, sleeper_a, (int3) { 0, 0, 0 });
    zox_tst_check(zox_has(a, HomePosition), "the sleeper's player has no HomePosition");
    zox_tst_check(!zox_has(b, HomePosition), "the other player got a HomePosition");
    const float3 home = zox_getv(a, HomePosition);
    character_sleep(world, sleeper_b, (int3) { 8, 0, 0 });
    const float3 bhome = zox_getv(b, HomePosition);
    zox_tst_check(bhome.x >= 6 && bhome.x <= 10, "the second bed's HomePosition is not by its bed [%f]", bhome.x);
    zox_tst_check(float3_distance(zox_getv(a, HomePosition), home) < 0.01f, "the first player's HomePosition moved");
    zox_delete(sleeper_a);
    zox_delete(sleeper_b);
    zox_delete(a);
    zox_delete(b);
}