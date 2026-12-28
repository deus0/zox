/*
 * +------------------------------------------------------------------+
 * | Zox Module: Turrets                                              |
 * |                                                                  |
 * |  Sight - Aim - Joints - Shots - Levels - Models                  |
 * |                                                                  |
 * |  Uses: Vodes - Block Datas - Physics3 - Senses - Skills - Stats  |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  - a turret is a block (BlockTurret) lying on the side it was placed on (BlockClinging), its block vox the base
 *  - spawned, its block vox gets the turret's parts under it (eve/spawned.c): a mount turning about the base's way out,
 *    and on it a head, pitching. A block's rules place it, light it, break it and save it (doc/modules/turrets.md)
 */
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif
#include "dbg/_.c"

void import_turrets(ecs* world) {
    zox_module(turrets);
    zox_components_turrets(world);
    spawn_prefabs_turrets(world);
    zox_systems_turrets(world);
    zox_events_turrets(world);
    zox_debug_turrets(world);
#ifdef zox_tests
    zox_tsts_turrets(world);
#endif
}
