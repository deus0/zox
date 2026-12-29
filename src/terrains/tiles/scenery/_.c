// What stands on a tile terrain's ground behind it, trees, touched by nothing
//  - a realm's kinds (SceneryKind2): the block each stands on, how likely it is, its pictures by its graph, one for a few seeds
//  - a chunk stands its own on its surface by the realm's seed (sys/stand.c), its children: the same each time it's made, freed with it
#include "com/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_tile_scenery(ecs* world) {
    zox_module(tile_scenery);
    zox_components_tile_scenery(world);
    zox_systems_tile_scenery(world);
    zox_events_tile_scenery(world);
#ifdef zox_tests
    zox_tsts_tile_scenery();
#endif
}
