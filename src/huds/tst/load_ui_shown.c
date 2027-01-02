// tst: load_ui_shown, only a game whose land streams in shows its chunks loading (eve/load.c)
//  - a game with a player and its canvas begins to load: zox_game_mode_3D has the load ui, gone at its end. Its bar
//    follows the realm's terrain, that spawns after it as in a game (zox_game_terrain_spawn). The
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
    const entity realm = zox_new();
    zox_link(world, game, RealmLink, realm);
    const byte types[] = { zox_game_mode_3D, zox_game_mode_2D, zox_game_mode_poly };
    for (byte i = 0; i < 3; i++) {
        zox_game_type = types[i];
        game_state_load(world, game, zox_game_load_begin);
        const entity load_ui = zox_get_child_by_id(world, canvas, zox_id(LoadUI));
        const byte shown = zox_valid(load_ui);
        zox_tst_check(shown == (types[i] == zox_game_mode_3D), "game type [%i]: the load ui shown [%i]", types[i], shown);
        if (shown) {
            const entity bar = zox_get_child_by_id(world, load_ui, zox_id(LoadUIBar));
            const entity chunks = zox_get_child_by_id(world, load_ui, zox_id(LoadUIChunks));
            zox_run(world, zox_id(load_ui_bar_system));
            zox_tst_check(zox_valid(bar) && zox_getv(bar, BarLevel) == 0, "the bar isn't empty with no terrain yet");
            const entity terrain = zox_new();
            zox_set_parent(world, terrain, realm);
            zox_setv(terrain, StreamLoaded, stream_near_chunks(realm_world_height(world, realm)));
            zox_run(world, zox_id(load_ui_bar_system));
            zox_tst_check(zox_valid(bar) && zox_getv(bar, BarLevel) == 1, "the bar doesn't follow the terrain spawned after it");
            zox_tst_check(zox_valid(chunks) && zox_get_link(world, chunks, RealmLink) == realm, "the chunks text isn't the realm's");
            zox_delete(terrain);
        }
        zox_tst_check(load_dark, "game type [%i]: the eyes are open loading", types[i]);
        game_state_load(world, game, zox_game_load_end);
        zox_tst_check(!zox_valid(zox_get_child_by_id(world, canvas, zox_id(LoadUI))), "game type [%i]: the load ui stayed", types[i]);
        zox_tst_check(!load_dark, "game type [%i]: the eyes stayed shut", types[i]);
    }
    zox_game_type = old_type;
    load_dark = old_dark;
    zox_delete(game);
    zox_delete(realm);
}
