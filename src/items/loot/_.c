/*
 * +------------------------------------------------------+
 * | Zox Module: Loot (items submodule)                   |
 * |                                                      |
 * |  Loots - Chances - Groups - Rolls                    |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  - a loot is an item and its chance, a loot group an entity whose children are loots (ins/loot.c). A game spawns its
 *    realm's groups, there are none of the engine's
 *  - what gives loot links its group (LootLink) and rolls it with a seed (loot_roll, fun/roll.c): a chest opened
 *    (vodes/chests), a character killed, a block smashed (pickups)
 */
#include "com/_.c"
#include "ins/_.c"
#include "fun/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_loot(ecs* world) {
    zox_module(loot);
    zox_components_loot(world);
#ifdef zox_tests
    zox_tsts_loot(world);
#endif
}
