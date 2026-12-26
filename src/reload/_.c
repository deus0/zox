/*
 * +------------------------------------------------------------------+
 * | Zox Module: Reload                                               |
 * |                                                                  |
 * |  A module's new build taken into the program while it runs       |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - a module built as a library (bsh/devops/library.sh), opened, each function the program has of it made to jump
 *        to the new one: systems, observers, hooks, spawners, whoever holds or calls it. Nothing is registered again
 *      - debug builds on linux x64, linked with build.sh --reload; elsewhere the module is empty
 *      - doc/engine/modules.md
 *
 * */
#if defined(zox_debug) && defined(zox_linux) && defined(__x86_64__) && !defined(zox_android)
    #define zox_reload
#endif
#ifdef zox_reload
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif
#endif

void import_reload(ecs* world) {
    zox_module(reload);
#ifdef zox_reload
    zox_components_reload(world);
    zox_events_reload(world);
#ifdef zox_tests
    zox_tsts_reload(world);
#endif
#endif
}
