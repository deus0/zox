// a head a little loose on its neck (head_steady_system): its body's turn this frame leaves it behind (head_trail), and it goes
//  along with some of its body's lean (head_loll)
static void head_loose(ecs* world, entity skeleton, const skeleton_now* now, float3 body_up, float4* own, float4* look) {
    const float3 was = float4_rotate_float3(quaternion_inverse(now->last_inverse), float3_forward);
    const float3 ahead = float4_rotate_float3(now->now_rotation, float3_forward);
    const float turn = float3_angle_about(physics3_flatten(was, body_up), physics3_flatten(ahead, body_up), body_up);
    *own = quaternion_rotate(quaternion_from_axis_angle(float3_up, clampf(-turn * head_trail, -0.5f, 0.5f)), *own);
    const float3 lean = float4_rotate_float3(quaternion_inverse(now->now_rotation), zox_getv(skeleton, MotionLean));
    *look = quaternion_rotate(quaternion_from_euler((float3) { atanf(lean.z) * head_loll, 0, -atanf(lean.x) * head_loll }), *look);
}
