// tst: load_ui_shown, only a game whose land streams in shows its chunks loading (eve/load.c)
//  - a game with a player and its canvas begins to load: zox_game_mode_3D has the load ui, gone at its end. The
//    others (2D, a heightmap) have none, the eyes shut all the same
//  - run: bash bsh/tst.sh load_ui_shown
static byte zox_tst_load_ui_shown_ready(ecs* world) {
    return zox_valid(zox_tst_ui_fixture_canvas(world));
}

static void zox_tst_load_ui_shown_check(ecs* world) {
    const byte old_type = zox_game_type, old_dark = load_dark;
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    const entity game = zox_new(), player = zox_new();
    zox_add(player, Player);
    zox_set_parent(world, player, game);
    zox_link(world, player, CanvasLink, canvas);
    const byte types[] = { zox_game_mode_3D, zox_game_mode_2D, zox_game_mode_poly };
    for (byte i = 0; i < 3; i++) {
        zox_game_type = types[i];
        game_state_load(world, game, zox_game_load_begin);
        const byte shown = zox_valid(zox_get_child_by_id(world, canvas, zox_id(LoadUI)));
        zox_tst_check(shown == (types[i] == zox_game_mode_3D), "game type [%i]: the load ui shown [%i]", types[i], shown);
        zox_tst_check(load_dark, "game type [%i]: the eyes are open loading", types[i]);
        game_state_load(world, game, zox_game_load_end);
        zox_tst_check(!zox_valid(zox_get_child_by_id(world, canvas, zox_id(LoadUI))), "game type [%i]: the load ui stayed", types[i]);
        zox_tst_check(!load_dark, "game type [%i]: the eyes stayed shut", types[i]);
    }
    zox_game_type = old_type;
    load_dark = old_dark;
    zox_delete(game);
}
