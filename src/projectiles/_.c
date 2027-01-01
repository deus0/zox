/*
 * +------------------------------------------------------------------+
 * | Zox Module: Projectiles                                          |
 * |                                                                  |
 * |  Flight - Collision - Impact - Damage - Projectile State         |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  TODO:
 *
 *      - Vox Model option
 *      - Spawn Sound
 *      - Destroy Sound
 *      - Scale Animation Curve
 *      - Child Particles
 *
 */
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
// #include "sys/_.c"

void import_projectiles(ecs* world) {
    zox_module(projectiles);
    zox_components_projectiles(world);
    // zox_systems_projectiles(world);
    zox_define_prefabs_projectiles(world);
}
