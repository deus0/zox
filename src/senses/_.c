/*
 * +------------------------------------------------------------------+
 * | Zox Module: Senses                                               |
 * |                                                                  |
 * |  What someone sees and hears: who, where, how clearly, how long  |
 * |  ago. Anyone's, a player's or an npc's (doc/modules/senses.md)   |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_senses(ecs* world) {
    zox_module(senses);
    zox_components_senses(world);
    zox_prefabs_senses(world);
    zox_systems_senses(world);
#ifdef zox_tests
    zox_tsts_senses(world);
#endif
}
