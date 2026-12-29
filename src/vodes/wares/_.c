/*
 * +--------------------------------------------------------------+
 * | Zox Module: Wares                                            |
 * |                                                              |
 * |  Displays - Items For Sale                                   |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a display block (BlockDisplayStand, BlockDisplayShelf) has places for wares (Ware): items for sale lying on it, its vode's children,
 *    so they come and go with it. Who puts them there is what owns the display (towns' shops, towns/sys/stock.c)
 *  - a place sold is a bit of its block's active byte, so it's still empty when its chunk's loaded again
 */
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"

void import_wares(ecs* world) {
    zox_module(wares);
    zox_components_wares(world);
    zox_systems_wares(world);
}
