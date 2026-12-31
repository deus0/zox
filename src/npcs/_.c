/*
 * +------------------------------------------------------------------+
 * | Zox Module: NPCs                                                 |
 * |                                                                  |
 * |  Characters - Spawning - Placement - Schedules - NPC State       |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "dbg/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif
#include "copies/_.c"
#include "npcs2/_.c"

#ifdef zox_tests
// the test level (games/tst/level.c): no npcs streamed in, a test spawns its own
void zox_tst_level_npcs() {
    disable_npcs = 1;
}
#endif

void import_npcs(ecs* world) {
    zox_module(npcs);
    zox_components_characters3_terrain(world);
    zox_systems_characters3_terrain(world);
    // its settings: spawned under the settings entity, applied when one changes
    zox_events_characters3_terrain(world);
    spawn_view_character(world);
    spawn_npc_range_arg(world);
    npc_says_npcs(world);
    spawn_view_motion(world);
    spawn_view_ways(world);
#ifdef zox_tests
    zox_tsts_npcs(world);
#endif
    spawn_prefabs_characters3_terrain(world);
    zox_add_module(npccopies);
    zox_add_module(npcs2);
#ifdef zox_tests
    zox_tst_add_level(zox_tst_level_npcs);
#endif
}
