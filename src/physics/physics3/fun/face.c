// turns it to face a direction by a torque on its spin, never its rotation: the spin that closes the gap at
//  turn_rate (never more than turn_gap_max of it in a frame), the torque that lands its spin there this frame with its
//  spin's drag (spin3_damped_system, physics/fun: w' = w keep + a g); steady at any frame rate (a spring, 400 and 30
//  damping, spun up past 0.07s frames: tst physics_turn spun at 25 radians a second)
static inline void physics3_face(float4 rotation, Alpha3D* alpha, float3 omega, float3 face, float3 up) {
    const float dt = (float) zox_delta_time;
    const float3 forward = float4_rotate_float3(rotation, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 });
    const float3 current_flat = physics3_flatten(forward, up);
    const float3 face_flat = physics3_flatten(face, up);
    if (float3_length(current_flat) < 0.0001f || float3_length(face_flat) < 0.0001f) {
        return;
    }
    const float3 current = float3_normalize(current_flat);
    const float3 wanted = float3_normalize(face_flat);
    const float error = atan2f(float3_dot(up, float3_cross(current, wanted)),
        clampf(float3_dot(current, wanted), -1, 1));
    const float3 body_up = float3_normalize(physics3_world_to_body(rotation, up));
    const float omega_up = float3_dot(omega, body_up);
    if (!(dt > 0) || (fabsf(error) < 0.001f && fabsf(omega_up) < 0.01f)) {
        return;
    }
    const physics_step step = physics_step_new(omega_dissipation3, dt);
    const float spin = error * float_min(turn_rate, turn_gap_max / dt);
    const float torque = (spin - omega_up * step.keep) / step.g;
    alpha->value = float3_add(alpha->value, float3_scale(body_up, clampf(torque, -turn_torque_max, turn_torque_max)));
}
