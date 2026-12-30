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
zox_tag(Projectile);
zox_tag(ProjectileOwnHit);  // what it meets is another system's, not a hit's damage (skills' projectile_hit_system)
zox_tag(ProjectileUser);    // projectile -> who fired it, never hit by it
zox_tag(ProjectileSkill);   // projectile -> the skill that fired it
zoxc_float3(Muzzle);        // on what's fired from: its barrel's end from its middle, in its frame, along its barrel
zox_tag(MuzzleLink);        // a user -> what it fires from (a turret's head), its hand without one (fun/shoot_point.c)
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
// #include "sys/_.c"

void import_projectiles(ecs* world) {
    zox_module(projectiles);
    zoxd_tag(Projectile);
    zoxd_tag(ProjectileOwnHit);
    zoxd_nf_link(ProjectileUser);
    zoxd_nf_link(ProjectileSkill);
    zoxd_float3(Muzzle);
    zoxd_nf_link(MuzzleLink);
    // zox_systems_projectiles(world);
    zox_define_prefabs_projectiles(world);
}
