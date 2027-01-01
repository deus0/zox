/*
 * +------------------------------------------------------------------+
 * | Zox Module: Players                                              |
 * |                                                                  |
 * |  Profiles - Progress - Identity - Stats - Player State           |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "sta/_.c"
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_players(ecs* world) {
    zox_module(players);
    zox_components_players(world);
    zox_systems_players(world);
    zox_systems_input_actions(world);
    zox_events_players(world);
#ifdef zox_tests
    zox_tsts_players(world);
#endif
    spawn_prefabs_players(world);
    // add_to_event_game_state((zox_game_event) { &game_state_players });
}
