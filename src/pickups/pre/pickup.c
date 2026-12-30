// what any is, 3D or 2D
static void set_prefab_pickup(ecs* world, entity e) {
    zox_add(e, Pickup);
    zox_setv(e, PickedUp, pickup_state_none);
    zox_setv(e, PickupTime, 0);
    zox_setv(e, SphereRadius, 0.15f);
    zox_setv(e, CollisionDisabled, 0);
}

// a 2D one: a picture on the ground, under who walks there
static entity spawn_prefab_pickup2(ecs* world) {
    zox_prefab();
    zox_prefab_name("pickup2");
    set_prefab_pickup(world, e);
    zox_setv(e, Position2, float2_zero);
    zox_setv(e, Rotation2, -90 * degrees_to_radians);   // its picture upright
    zox_setv(e, Scale1, 1);
    zox_setv(e, FlipX, 0);
    zox_setv(e, Brightness, 1);
    zox_setv(e, PictureDepth, 0.05f);
    zox_add(e, Sensable);
    return e;
}

// based off cube prefab
entity spawn_prefab_pickup(
    ecs* world,
    entity prefab)
{
    float3 rotation_euler = (float3) {
        0,
        pickup_rotaion_speed * degrees_to_radians,
        0
    };
    float4 rotation_speed = quaternion_from_euler(rotation_euler);
    zox_prefab_child(prefab);
    zox_prefab_name("pickup");
    set_prefab_pickup(world, e);
    zox_setv(e, EternalRotation, rotation_speed);
    zox_setv(e, OverlapEvent, &on_overlap_pickup);
    zox_add(e, SphereCollider);
    return e;
}
