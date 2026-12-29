/*
 * +------------------------------------------------------------------+
 * | Zox Module: Npc Copies                                           |
 * |                                                                  |
 * |  What of an npc is told to another machine - It made again there |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  A room's npcs are run by its host, the others have copies (doc/modules/npcs.md#in-a-room):
 *
 *      - told: its kind, its seed and levels (NpcMade), its place and turn, that it's Dead. All else is worked out from those
 *      - a copy comes whole and is set up as its kind's spawn does (fun/ready.c). It has no brain (Npc)
 */
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_npccopies(ecs* world) {
    zox_module(npccopies);
    zox_components_npccopies(world);
    zox_systems_npccopies(world);
    zox_events_npccopies(world);
#ifdef zox_tests
    zox_tsts_npccopies(world);
#endif
}
