// tst: game_play_at_boot, a game that plays at boot: a bare game that gets to its boot state has a new realm and starts
//  loading, with no menu, player or screen
//  - run: bash bsh/tst.sh game_play_at_boot --module games
static entity zox_tst_boot_game;

static byte zox_tst_game_play_at_boot_ready(ecs* world) {
    if (!zox_tst_boot_game) {
        const entity e = zox_tst_boot_game = zox_new();
        zox_add(e, Game);
        zox_setv(e, LastGameState, zox_game_none);
        zox_setv(e, GameState, zox_game_none);
        zox_setv(e, GameStateTarget, zox_game_boot);
        zox_setv(e, GameStateWait, 0);
        zox_setv(e, GameStateTime, zox_current_time);
        return 0;
    }
    zox_tst_waiting = "the game to start loading";
    return zox_getv(zox_tst_boot_game, GameState) >= zox_game_load_start;
}

static void zox_tst_game_play_at_boot_check(ecs* world) {
    const entity realm = zox_get_link(world, zox_tst_boot_game, RealmLink);
    zox_tst_check(zox_valid(realm), "the game has no realm");
    zox_tst_check(zox_valid(realm) && zox_get_link(world, realm, GameLink) == zox_tst_boot_game, "the realm isn't the game's");
}

static void zox_tst_game_play_at_boot_setup(void) {
    ecs* world = zox_tst_world;
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}

void zox_tsts_game_boot(ecs* world) {
    zox_tst_add("game_play_at_boot", zox_tst_game_play_at_boot_ready, zox_tst_game_play_at_boot_check, 5);
    zox_tst_set_setup("game_play_at_boot", zox_tst_game_play_at_boot_setup, 1);
}
