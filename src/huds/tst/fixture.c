// The huds fixture: a module build boots no game (main.c's does), its menu tests boot this one
//  - the renderer fixture's app, a game linked to it, its devices, the first player and its screen (players, huds'
//    spawn_player_screen), then on the game's boot state (its screen's shaders ready) the start menu, as a game's
//    (game_menu_at_boot_event)
//  - zox_tst_huds_set_app: a test on the menus, the full app boots its own
#if defined(zox_module_universe) && defined(zox_sdl)
void zox_tst_huds_setup(void) {
    ecs* world = zox_tst_world;
    const entity app = zox_tst_renderer_boot(world, "huds");
    if (!app) {
        return;
    }
    // linked before its boot (Booted, next frame) spawns its players on it
    const entity game = spawn_game(world);
    zox_set_parent(world, game, app);
    zox_link(world, app, GameLink, game);
    spawn_devices_on_app(world, app);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(game_menu_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
#define zox_tst_huds_setup_or(fun) zox_tst_huds_setup
#define zox_tst_huds_fixture    // a setup of a test's own boots it too: #ifdef zox_tst_huds_fixture
#else
#define zox_tst_huds_setup_or(fun) fun
#endif

// an app test on the menus (its menus checked, --autostart ignored)
void zox_tst_huds_set_app(const char* name) {
    zox_tst_set_setup(name, zox_tst_huds_setup_or(NULL), 1);
    zox_tst_set_app(name);
}
