/*
 * +------------------------------------------------------------------+
 * | Zox Module: Games                                                   |
 * |                                                                  |
 * |  Sessions - Modes - Rules - Worlds - Game State                    |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - Games sits above Players
 *      - Handles Game Orchestration
 *      - Spawns Terrain and Player Characters
 *
 *  TODO:
 *
 *      - Remove GameStateTarget and just set directly
 *
 * */
#include "dat/_.c"
#include "com/_.c"
#ifdef zox_tests
#include "tst/level.c"
#endif
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/realm_paused.c"
#include "tst/state.c"
#include "tst/boot.c"
#endif
#include "games2/_.c"
#include "games2/_.c"
#ifndef zox_disable_net
    #include "net/_.c"
#endif

void import_games(ecs* world) {
    zox_module(games);
    zox_launch_help("Game",
        "        --freeroam          free camera, not attached to the character\n");
#ifdef zox_tests
    zox_tsts_game_states(world);
    zox_tsts_game_boot(world);
#endif
    zox_components_games(world);
    zox_systems_games(world);
    zox_events_games(world);
    spawn_launch_arg(world, zox_lookup(world, "games"), "--freeroam");
    spawn_prefabs_games(world);
#ifndef zox_disable_net
    zox_add_module(gamesnet);
#endif
    // zox_module_dispose(dispose_games);
    // initialize_events_games();
}

