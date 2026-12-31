/*
 * +------------------------------------------------------+
 * | Zox Module: Tile Terrains                            |
 * |                                                      |
 * |  2D worlds of tiles - Bodies on them                 |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - a terrain is a Chunk2Parent, its tiles its realm's 2D blocks; a block's BlockCollider says it's solid
 *      - doc/modules/physics.md, Tiles
 *
 * */

#include "com/_.c"
#include "fun/_.c"
#include "fun/way.c"
#include "fun/sight.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "scenery/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_tile_terrains(ecs* world) {
    zox_module(tile_terrains);
    zox_components_tile_terrains(world);
    zox_systems_tile_terrains(world);
    zox_events_tile_terrains(world);
    zox_add_module(tile_scenery);
#ifdef zox_tests
    zox_tsts_tile_terrains();
#endif
}
