// where a user fires from and which way (-z of its rotation): what it fires with (MuzzleLink: a turret's head), from its
//  barrel's end along it; else its hand, its view, or itself
void user_shoot_point(ecs* world, entity user, float3* position, float4* rotation) {
    const entity with = zox_get_link(world, user, MuzzleLink);
    const entity skeleton = get_skeleton(world, user);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    const entity camera = zox_get_link(world, user, CameraLink);
    const entity from = zox_valid(with) ? with : zox_valid(hand) ? hand : zox_valid(camera) ? camera : user;
    *position = zox_getv(from, Position3D);
    *rotation = zox_getv(from, Rotation3D);
    if (from == with) {
        const float3 barrel = zox_getv(with, Muzzle);
        *position = float3_add(*position, float4_rotate_float3(*rotation, barrel));
        *rotation = quaternion_rotate(*rotation, quaternion_from_between_vectors((float3) { 0, 0, -1 }, float3_normalize(barrel)));
    } else if (from == hand) {
        // it hangs down at rest: along the arm
        *rotation = quaternion_rotate(*rotation, euler_to_quaternion((float3) { -90 * degrees_to_radians, 0, 0 }));
    }
}

// which way what goes straight and at once is fired: at what its user aims at (RaycastAim), else along user_shoot_point's rotation
float3 user_aim_way(ecs* world, entity user, float3 position, float4 rotation) {
    return zox_has(user, RaycastAim) ?
        float3_normalize(float3_sub(zox_getv(user, RaycastAim), position)) :
        float4_rotate_float3(rotation, (float3) { 0, 0, -1 });
}
