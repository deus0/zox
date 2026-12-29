/*
 * +--------------------------------------------------------+
 * | Zox Module: Navi                                       |
 * |                                                        |
 * |  Heat Of The Ground - Where Npcs Walk                  |
 * |                                                        |
 * |  Uses: Chunks - Blocks - Regions - Octrees             |
 * |                                                        |
 * +--------------------------------------------------------+
 *
 *  - a terrain chunk's NaviOctree: how good it is to walk anywhere in it, one for every npc, a byte a node beside its
 *    voxels (doc/plans/pathfinding.md). Only the chunks that have the component: whoever needs a chunk's adds it (npcs, the
 *    ones they spawn in) and takes it off again
 *  - worked out on the workers (navi_build_system) once it's there and as voxels change in it or by it (eve/). A new
 *    octree is set each time, it lands at the merge: readers need no lock and see the last whole one
 *  - what makes ground hot or cold is on the block: BlockRoad, BlockDoor, BlockFire, BlockWaterLevel, its BlockCollider;
 *    and the zones people live in (regions' ZoneSettled)
 *  - fun/way.c: where an npc may go by it (wander_system)
 *  - fun/path.c: the way to somewhere further, round what's between (A*). One asks for it with navi_path_to, searches some of it a
 *    frame on a worker (sys/path.c) and has it as its PathWaypoints
 */
#include "com/_.c"
#include "com/path.c"
#include "fun/build.c"
#include "fun/way.c"
#include "fun/path.c"
#include "sys/_.c"
#include "sys/path.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_navi(ecs* world) {
    zox_module(navi);
    zox_components_navi(world);
    zox_systems_navi(world);
    zox_components_path(world);
    zox_systems_path(world);
    zox_events_navi(world);
#ifdef zox_tests
    zox_tsts_navi();
#endif
}
