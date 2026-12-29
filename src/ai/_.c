/*
 * +--------------------------------------------------------+
 * | Zox Module: AI                                         |
 * |                                                        |
 * |  Decisions - Goals - Awareness - Behavior - Navigation |
 * |                                                        |
 * |  Uses: Characters                                      |
 * |                                                        |
 * +--------------------------------------------------------+
 */
// TODO: Rename back to AI and rename TerrainNpcs to npcs
float default_npc_follow_distance = 0.45f;
// TODO: a threat level - if you are higher level than npc they should have higher chance to flee!
#include "com/_.c"
#include "sta/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/skills.c"   // before its systems, they pick skills by it
#include "navi/_.c"      // before its systems, they go by its heat
#include "sys/_.c"
#include "fun/_.c"
#include "eve/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_ai(ecs* world) {
    zox_module(ai);
    zox_components_npcs(world);
    zox_add_module(navi);
    zox_systems_npcs(world);
    spawn_prefabs_npcs(world);
    zox_events_ai(world);
    zox_systems_npc_view(world);
#ifdef zox_tests
    zox_tsts_ai();
#endif
}
