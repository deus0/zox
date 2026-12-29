// tst: saving_screen, the screen of a game that leaves while its save takes long, and the one when it failed
//  - saving: after a moment its screen shows, with Cancel; Cancel asks for the state the game was in
//  - failed (its tag, the error kept): the screen says why, with Back (the same) and Leave without saving (the end)
//  - the menus fixture's game, no realm: its state set as its state system does it
//  - its screens saved as saving.png and saving_failed.png in the test's folder (the pictures to look at)
//  - run: bash bsh/tst.sh saving_screen --game menu (the sample with a main menu: the cube has none)
static int zox_tst_saving_screen_stage = 0, zox_tst_saving_screen_frames = 0;

// 0 until the screen could be read
static byte zox_tst_saving_screen_picture(const char* name) {
    int2 size;
    byte* pixels = zox_tst_screen(&size);
    if (!pixels) {
        return 0;
    }
    zox_save_png(zox_tst_path(name), pixels, size.x, size.y);
    zox_log("[tst] the screen saved as [%s]", zox_tst_path(name));
    free(pixels);
    return 1;
}

static entity zox_tst_saving_screen_menu(ecs* world) {
    const entity canvas = shared_canvas;
    return zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(MenuSaving)) : 0;
}

static byte zox_tst_saving_screen_ready(ecs* world) {
    const entity player = zox_players[0];
    zox_tst_progress(zox_tst_saving_screen_stage * 1000 + zox_tst_saving_screen_frames % 1000);
    zox_tst_waiting = "the player's canvas";
    if (!zox_valid(player) || !zox_valid(zox_get_link(world, player, CanvasLink))) {
        return 0;
    }
    // the fixture's game, settled at the menu with no realm: its state and target set together, as pause_settings does
    const entity game = zox_get_link(world, player, GameLink);
    if (!zox_valid(game) || !zox_valid(zox_get_link(world, player, MenuStart))) {
        zox_tst_waiting = "the fixture's game";
        return 0;
    }
    const entity menu = zox_tst_saving_screen_menu(world);
    zox_tst_saving_screen_frames++;
    switch (zox_tst_saving_screen_stage) {
        case 0:
            zox_setv(game, LastGameState, zox_game_state_paused);
            zox_setv(game, GameStateTarget, zox_game_state_saving);
            zox_setv(game, GameState, zox_game_state_saving);
            game_state_pause_menu(world, game, zox_game_state_saving);
            zox_tst_check(!zox_tst_saving_screen_menu(world), "its screen showed at once (a quick save would flash it)");
            break;
        case 1:
            zox_tst_waiting = "the saving screen, after a moment";
            int2 at;
            const entity cancel = menu ? zox_tst_find_click(world, menu, &button_event_saving_cancel) : 0;
            static zox_tst_ui_settle settle_saving;
            if (!cancel || !zox_tst_ui_pointer_position(world, shared_canvas, cancel, &at) ||
                !zox_tst_ui_settled(world, shared_canvas, menu, &settle_saving) || settle_saving.held < 10)
            {
                return 0;
            }
            zox_tst_check(!zox_tst_find_click(world, menu, &button_event_saving_leave), "saving, it offers leaving already");
            if (!zox_tst_saving_screen_picture("saving.png")) {
                return 0;
            }
            zox_add(game, GameSavingFailed);
            set_GameSavingError(world, game, "No space left on device");
            break;
        case 2: {
            zox_tst_waiting = "the failed screen";
            const entity leave = menu ? zox_tst_find_click(world, menu, &button_event_saving_leave) : 0;
            int2 at;
            static zox_tst_ui_settle settle_failed;
            if (!leave || !zox_tst_ui_pointer_position(world, shared_canvas, leave, &at) ||
                !zox_tst_ui_settled(world, shared_canvas, menu, &settle_failed) || settle_failed.held < 10)
            {
                return 0;
            }
            if (!zox_tst_saving_screen_picture("saving_failed.png")) {
                return 0;
            }
            zox_tst_check(zox_tst_find_click(world, menu, &button_event_saving_cancel), "failed, it has no Back");
            zox_tst_click(world, player, zox_tst_find_click(world, menu, &button_event_saving_cancel));
            zox_tst_check(zox_getv(game, GameStateTarget) == zox_game_state_paused, "Back asked for state [%i], not the one before it",
                zox_getv(game, GameStateTarget));
            zox_setv(game, GameStateTarget, zox_game_state_saving);     // no realm here for the state system to go on with
            break;
        }
        default:
            zox_tst_waiting = "Leave";
            zox_tst_click(world, player, zox_tst_find_click(world, menu, &button_event_saving_leave));
            zox_tst_check(zox_getv(game, GameStateTarget) == zox_game_state_the_end, "Leave didn't ask for the end");
            zox_setv(game, GameStateTarget, zox_game_state_saving);
            zox_setv(game, GameState, zox_game_none);
            zox_setv(game, GameStateTarget, zox_game_none);
            game_state_pause_menu(world, game, zox_game_none);
            return 1;
    }
    zox_tst_saving_screen_stage++;
    zox_tst_saving_screen_frames = 0;
    return 0;
}

static void zox_tst_saving_screen_check(ecs* world) {
    (void) world;
}
