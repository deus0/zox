zox_tag(NoClip);
zoxc_byte(CollisionDisabled);
zox_tag(SolidBox);   // a solid box others are pushed out of, as it is now: a door as it swings, a wall or a crate of a level
zoxc_float3(ColliderOffset); // its box's middle off its Position3D, in its own frame (a door's panel off its vox's middle)
zoxc(ColliderHole, obb);     // a body's way through solid cells: the ones whose middle is in this box are open to it alone

void zox_components_colliders(ecs* world) {
    zoxd_tag(NoClip);
    zoxd_byte(CollisionDisabled);
    zoxd_tag(SolidBox);
    zoxd_float3(ColliderOffset);
    zoxd(ColliderHole);
}
