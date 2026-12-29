/*
 * +--------------------------------------------------------------+
 * | Zox Module: Wares                                            |
 * |                                                              |
 * |  Displays - Items For Sale - Prices - Buying                 |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a display block (BlockDisplayStand, BlockDisplayShelf) has places for wares (Ware): items for sale lying on it, its vode's children,
 *    so they come and go with it. Who puts them there is what owns the display (towns' shops, towns/sys/stock.c)
 *  - looked at (WareLook, sys/look.c) it turns, its name and price over it (eve/price.c, ins/label.c)
 *  - used it's in the hand (CarryLink), the actionbar dimmed and a slot of its own beside it (ins/slot.c). Let go of it's back in its place
 *  - a merchant talked to (WareDialogue, eve/talk.c) offers it for its price: paid in the realm's coins, change given (fun/pay.c), it's theirs
 *  - a place sold is a bit of its block's active byte, so it's still empty when its chunk's loaded again
 */
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "eve/_.c"
#include "sys/_.c"

void import_wares(ecs* world) {
    zox_module(wares);
    zox_components_wares(world);
    zox_events_wares(world);
    zox_systems_wares(world);
}
