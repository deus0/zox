zox_tag(Projectile);
zox_tag(ProjectileOwnHit);  // what it meets is another system's, not a hit's damage (skills' projectile_hit_system)
zox_tag(ProjectileUser);    // projectile -> who fired it, never hit by it
zox_tag(ProjectileSkill);   // projectile -> the skill that fired it
zoxc_float3(Muzzle);        // on what's fired from: its barrel's end from its middle, in its frame, along its barrel
zox_tag(MuzzleLink);        // a user -> what it fires from (a turret's head), its hand without one (fun/shoot_point.c)

void zox_components_projectiles(ecs* world) {
    zoxd_tag(Projectile);
    zoxd_tag(ProjectileOwnHit);
    zoxd_nf_link(ProjectileUser);
    zoxd_nf_link(ProjectileSkill);
    zoxd_float3(Muzzle);
    zoxd_nf_link(MuzzleLink);
}
