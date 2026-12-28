// where a turret's barrel is at rest, in its mount's frame: along its surface
#define turret_ahead ((float3) { 0, 1, 0 })

// a hinge's turn about its axis, radians
static inline float turret_part_angle(float4 rotation, float3 axis) {
    return float3_dot(physics3_rotation_turn(rotation), axis);
}

// how far a part turns from rest to aim along a way in its parent's frame; `now` if the way's along its axis
//  - the mount round to it, the head up to it, whichever way the mount still faces
static inline float turret_angle_to(float3 way, float3 axis, byte is_head, float now) {
    if (is_head) {
        const float3 up = float3_cross(axis, turret_ahead);
        const float high = float3_dot(way, up);
        return atan2f(high, float3_length(float3_sub(way, float3_scale(up, high))));
    }
    const float3 flat = float3_sub(way, float3_scale(axis, float3_dot(way, axis)));
    return float3_length(flat) < 0.01f * float3_length(way) ? now : float3_angle_about(turret_ahead, flat, axis);
}

// what's left to turn, the shorter way round (its hinge stops it at its limits, turn.c)
static inline float turret_turn_left(float now, float to) {
    return atan2f(sinf(to - now), cosf(to - now));
}

// a motor's acceleration for what's left to turn: as fast as it still stops in time from, at most its top speed
static inline float turret_motor_pull(float left, float spin, float2 motor, float dt) {
    if (dt <= 0) {
        return 0;
    }
    const float speed = fminf(fminf(motor.x, sqrtf(motor.y * fabsf(left))), fabsf(left) / dt);
    return clampf((copysignf(speed, left) - spin) / dt, -motor.y, motor.y);
}

// is a way (from its middle, in the world) one its head can point along, over a surface it lies on
static inline byte turret_reaches(float4 rotation, float3 way) {
    const float high = float3_dot(float4_rotate_float3(rotation, (float3) { 0, 0, 1 }), way);
    return high >= sinf(turret_pitch_limits.x) * float3_length(way);
}
