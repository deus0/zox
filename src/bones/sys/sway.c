// a bone bent by the wind (BoneSway): leaned a little with it, then swaying about that, along it and a little across
//  - only turned, about its joint and within its limits, so nothing stretches and what's on it goes with it
//  - how much from how thin it is (BoneSize, bone_sway_bend)
//  - each out of step with the rest: a gust passes over them by where they are, a stiff bone slower than a thin one
//  - the wind's one way for all (zox_wind), turned into the skeleton's own space

// at: its pivot in the skeleton's space, wind the same, time seconds
static inline float4 bone_sway_turn(float sway, float3 at, float3 wind, double time) {
    const double step = time - float3_dot(at, wind) * 0.55f - at.y * 0.25f;      // later downwind and up it
    const float pace = 0.9f + 9 * float_min(sway, 0.12f);
    const float own = at.x * 3.1f + at.y * 1.7f + at.z * 2.3f;                  // its own little beat
    const float along = 0.45f + 0.75f * sin(step * pace) + 0.35f * sin(step * pace * 2.17f + own);
    const float across = 0.4f * sin(step * pace * 0.73f + own);
    const float3 axis = float3_cross((float3) { 0, 1, 0 }, wind);
    const float3 turn = float3_scale(float3_add(float3_scale(axis, along), float3_scale(wind, across)), sway);
    const float angle = float3_length(turn);
    return angle > 1e-6f ? quaternion_from_axis_angle(float3_scale(turn, 1 / angle), angle) : quaternion_identity;
}

void bone_sway_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BoneSize);
    zox_sys_in(BonePosition);
    zox_sys_in(JointAxis);
    zox_sys_in(JointLimits);
    zox_sys_in(JointCone);
    zox_sys_out(LocalRotation3D);
    const float3 way = float3_normalize(zox_wind);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneSize, half);
        zox_sys_i(BonePosition, at);
        zox_sys_i(JointAxis, axis);
        zox_sys_i(JointLimits, limits);
        zox_sys_i(JointCone, cone);
        zox_sys_o(LocalRotation3D, turn);
        const entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!zox_valid(skeleton)) {
            continue;
        }
        const float3 stands = zox_getv(skeleton, Position3D);
        const float3 wind = float4_rotate_float3(quaternion_inverse(zox_getv(skeleton, Rotation3D)), way);
        const double time = zox_current_time - float3_dot(stands, way) * 0.55f;
        turn->value = joint_limit(bone_sway_turn(bone_sway_bend / half->value.x, at->value, wind, time), axis->value, limits->value, cone->value);
    }
    zox_sys_on_end();
} zoxd_system(bone_sway_system);
