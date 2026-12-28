// tst: zoxball_pose, a ball's halves are posed from its open lid, tilt and glow (sys/pose.c)
//  - a bare ball linked to a base and a lid, each with a place, a turn and a brightness
//  - shut and level: the base is at rest, the lid turned as the base, both a little brighter than plain for the glow
//  - open and tilted: the lid turns about its hinge by the angle asked for, the glow fades by the clock's step
static byte zox_tst_zoxball_pose_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_zoxball_half(ecs* world) {
    const entity half = zox_new();
    zox_setv(half, LocalPosition3D, ((float3) { 9, 9, 9 }));
    zox_setv(half, LocalRotation3D, ((float4) { 0, 0, 0, 0 }));
    zox_setv(half, Brightness, 0);
    return half;
}

static float zox_tst_zoxball_turn_apart(float4 a, float4 b) {
    return fabsf(a.x - b.x) + fabsf(a.y - b.y) + fabsf(a.z - b.z) + fabsf(a.w - b.w);
}

static void zox_tst_zoxball_pose_check(ecs* world) {
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    const entity ball = zox_new();
    zox_add(ball, Zoxball);
    zox_setv(ball, ZoxballOpen, 0);
    zox_setv(ball, ZoxballTilt, float2_zero);
    zox_setv(ball, ZoxballGlow, 1);
    const entity base = zox_tst_zoxball_half(world), lid = zox_tst_zoxball_half(world);
    zox_link(world, ball, ZoxballBase, base);
    zox_link(world, ball, ZoxballLid, lid);
    zox_run(world, zox_id(zoxball_pose_system));
    const float glow = expf(-zoxball_glow_fade / 60.0f);
    zox_tst_check(fabsf(zox_getv(ball, ZoxballGlow) - glow) < 0.0001f, "the glow is [%f], not faded to [%f]", zox_getv(ball, ZoxballGlow), glow);
    zox_tst_check(float3_distance(zox_getv(base, LocalPosition3D), float3_zero) < 0.0001f, "a level ball's base is [%f] from rest",
        float3_distance(zox_getv(base, LocalPosition3D), float3_zero));
    zox_tst_check(fabsf(zox_getv(base, Brightness) - (1 + glow)) < 0.0001f && fabsf(zox_getv(lid, Brightness) - (1 + glow)) < 0.0001f,
        "the halves' brightness is [%f] and [%f], not [%f]", zox_getv(base, Brightness), zox_getv(lid, Brightness), 1 + glow);
    zox_tst_check(zox_tst_zoxball_turn_apart(zox_getv(lid, LocalRotation3D), quaternion_identity) < 0.0001f, "a shut lid is turned");
    // open wide: the lid turns about its hinge by the angle, the base stays
    zox_setv(ball, ZoxballOpen, 1);
    zox_run(world, zox_id(zoxball_pose_system));
    const float4 turned = quaternion_from_axis_angle((float3) { 1, 0, 0 }, -zoxball_lid_angle);
    zox_tst_check(zox_tst_zoxball_turn_apart(zox_getv(lid, LocalRotation3D), turned) < 0.0001f, "an open lid is not turned by [%f]", -zoxball_lid_angle);
    zox_tst_check(zox_tst_zoxball_turn_apart(zox_getv(base, LocalRotation3D), quaternion_identity) < 0.0001f, "the base turned with the lid");
    zox_delta_time = previous_dt;
    zox_delete(ball);
    zox_delete(base);
    zox_delete(lid);
}
