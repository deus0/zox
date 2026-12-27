/*
 * +------------------------------------------------------------------+
 * | Zox Module: Stories                                              |
 * |                                                                  |
 * |  The world told and played in text, through a Terminal           |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
// doc/modules/stories.md
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_stories(ecs* world) {
    zox_module(stories);
    zox_events_stories(world);
#ifdef zox_tests
    zox_tsts_stories(world);
#endif
}
