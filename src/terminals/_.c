/*
 * +------------------------------------------------------------------+
 * | Zox Module: Terminals                                            |
 * |                                                                  |
 * |  A line typed and its answer - What's told - Choices             |
 * |  The real terminal (stdin and stdout), the ui's is huds'         |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
// doc/modules/terminals.md
// todo: if -- or - its a command, otherwise its a parameter input - sort this out and combine into one structure to use instead of the entire terminal input atm
#ifdef zox_headless
    byte headless = 1;
#else
    byte headless = 0;
#endif

#include "dat/terminal_inputs.c"
#include "com/_.c"
#include "fun/line.c"
#include "eve/_.c"
#include "sys/_.c"
#include "ins/stdio.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_terminals(ecs* world) {
    zox_module(terminals);
    zox_components_terminals(world);
    zox_events_terminals(world);
    zox_systems_terminals(world);
#ifdef zox_tests
    zox_tsts_terminals(world);
#endif
}
