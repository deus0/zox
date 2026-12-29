/*
 * +------------------------------------------------------+
 * | Zox Module: Pickups                                  |
 * |                                                      |
 * |  Loot - Drops - Collection - Spawning - State        |
 * |                                                      |
 * |  Uses: Physics - Geometry - Animations               |
 * |                                                      |
 * +------------------------------------------------------+
 */
// Uses: Geometry & Models
float item_pickup_scale = 0.125f * 1.5f;
const float player_pickup_radius = 0.6f;
double pickup_delay = 0.5;          // seconds a dropped item waits before it can be picked up
#define pickup_dropper_delay 3.0    // seconds more before the character that dropped it can take it again
// #define zox_prefabs_non_textured
#define pickup_rotaion_speed 40
zox_tag(Pickup);
zox_tag(PickUpperer);
zox_tag(PickupTaken);      // event: a pickup was taken (fun/collision.c), removed at the merge
zox_tag(PickupItemLink);   // the item just taken, on its taker
zoxc_state(PickedUp);
zoxc_double(PickupTime);    // when it can be picked up from, 0 at once
#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "dbg/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_pickups(ecs* world) {
    zox_module(pickups);
    zoxd_tag(Pickup);
    zoxd_tag(PickUpperer);
    zoxd_tag(PickupTaken);
    zoxd_nf_link(PickupItemLink);
    zoxd_state(PickedUp);
    zoxd_double(PickupTime);
    zox_components_pickups(world);
    zox_systems_pickups(world);
    spawn_prefabs_pickups(world);
    spawn_actions_pickups(world);
#ifdef zox_tests
    zox_tsts_pickups(world);
#endif
}
