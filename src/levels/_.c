/*
 * +------------------------------------------------------------------+
 * | Zox Module: Levels                                               |
 * |                                                                  |
 * |  Rooms - Doors - Lifts - Switches - Crates, By Node Graphs       |
 * |                                                                  |
 * |  Uses: Nodes - Builder - Bones (solid boxes) - Loose3 - Portals  |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  - a level is a graph of res/graphs (its first line "level <name>"): each line a room, a wall, a doorway, a switch, a portal.. in solid boxes,
 *    no terrain. A room is a file of its own and a level a file that puts them together (graph file=)
 *  - spawn_level(world, parent, name) builds one, once its file's read
 *  - doc/modules/levels.md
 */
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "eve/_.c"
#include "io/lines.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_levels(ecs* world) {
    zox_module(levels);
    zox_components_levels(world);
    set_level_lines(world);
    // who presses a plate is told by its light: a third of the wheel between them, and off a realm's own two
    spawn_color_light(world, "press_any", 60);
    spawn_color_light(world, "press_crate", -60);
    spawn_color_light(world, "press_all", 120);
    zox_systems_levels(world);
    zox_events_levels(world);
#ifdef zox_tests
    zox_tsts_levels();
#endif
}
