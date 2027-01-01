// tst: coop_pause_one, two players on one screen share one pause menu (fun/pause_canvas.c)
//  - the shared canvas: one over the whole window for every player, whoever paused; spawned once however many ask,
//    every player's CanvasLink reaches it, and as the game resumes none is left on either (bare: the canvas itself,
//    no game, no realm, no state)
//  - run: bash bsh/tst.sh coop_pause_one
static byte zox_tst_coop_pause_one_ready(ecs* world) {
    return zox_tst_ui_fixture_canvas(world) != 0;
}

static void zox_tst_coop_pause_one_check(ecs* world) {
    // a second player beside the fixture's first, both playing
    const entity second = zox_new();
    const entity saved_second = zox_players[1];
    const int saved_playing = players_playing;
    zox_players[1] = second;
    players_playing = 2;
    const entity one = spawn_shared_canvas(world);
    const entity again = spawn_shared_canvas(world);
    zox_tst_check(zox_valid(one) && again == one, "the shared canvas spawned twice: [%i] [%i]", zox_valid(one), zox_valid(again));
    int linked = 0;
    for (int i = 0; i < 2; i++) {
        const entity player = i == 0 ? zox_players[0] : second;
        zox_each_link(world, player, CanvasLink, canvas) {
            linked += canvas == one;
        }
    }
    zox_tst_check(linked == 2, "both players linked to the shared canvas: [%i] of 2", linked);
    despawn_shared_canvas(world);
    int left = 0;
    for (int i = 0; i < 2; i++) {
        const entity player = i == 0 ? zox_players[0] : second;
        zox_each_link(world, player, CanvasLink, canvas) {
            left += canvas == one;
        }
    }
    zox_tst_check(shared_canvas == 0 && !left, "the game resumed: shared [%i], links left [%i]", shared_canvas, left);
    zox_players[1] = saved_second;
    players_playing = saved_playing;
    zox_delete(second);
}
