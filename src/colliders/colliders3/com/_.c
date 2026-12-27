zox_tag(Capsule);
zox_tag(ColliderLink);
zox_tag(CapsuleBody);       // a body with a capsule (ColliderLink): it moves by it, on smooth land and solid boxes
zox_tag(SphereCollider);
zoxc_byte(Collision);       // a flag for sides collided with
zoxc_float3(CollisionDistance);
zoxc_float(BasicCollider);
zoxc_float(SphereRadius);
// what a body does as it touches another, once a frame each: told on a worker (loose3), so it only marks what it saw
zoxc_function(OverlapEvent, byte, ecs*, entity, entity);

void zox_components_colliders3(ecs* world) {
    zoxd_tag(Capsule);
    zoxd_nf_link(ColliderLink);
    zoxd_tag(CapsuleBody);
    zoxd_tag(SphereCollider);
    zoxd_byte(Collision);
    zoxd_float(BasicCollider);
    zoxd_float(SphereRadius);
    zoxd_float3(CollisionDistance);
    zoxd(OverlapEvent);
}
