/*
 * +--------------------------------------------------------------+
 * | Zox Module: Activations                                      |
 * |                                                              |
 * |  Right Click - Blocks By Kind                                |
 * |                                                              |
 * |  Uses: Raycasts - Doors - Beds                               |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a right click (TriggerActionB) on a block in reach uses it, by its kind (its tag): a door (BlockDoor) opens or
 *    closes (doors, door_toggle), a bed (BlockBed) is slept in (beds, character_sleep), a sign is reworded (signs,
 *    sign_use), a gravity cube (BlockGravity)
 *    switches on or off (block_toggle), flipping gravity round it (src/terrains/voxel/gravity)
 *  - any entity with TriggerActionB and a ray (raycast_of): a player's character today, npcs later; or
 *    a caster for a character (CharacterLink: an XR left hand, its own ray) in the character's range
 *  - what another machine switched (HeardSwitches, chunks3/edits) is switched here the same way
 */
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_activations(ecs* world) {
    zox_module(activations);
    zox_systems_activations(world);
#if defined(zox_tests) && !defined(zox_module_universe)
    zox_tsts_activations(world);
#endif
}
