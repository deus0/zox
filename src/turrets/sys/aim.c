// A turret's joints pulled to where it aims: a torque (Alpha3D) by its motor, on top of any other (a recoil's)
void turret_aim_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in_up(TargetPosition);
    zox_sys_in_up(Rotation3D);
    zox_sys_in(Position3D);
    zox_sys_in(LocalRotation3D);
    zox_sys_in(JointAxis);
    zox_sys_in(TurretMotor);
    zox_sys_in(ClockDelta);
    zox_sys_in(Omega3D);
    zox_sys_out(Alpha3D);
    zox_sys_is(TurretHead);
    const float4 to_parent = float4_inverse(up_Rotation3D->value);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Position3D, position);
        zox_sys_i(LocalRotation3D, local);
        zox_sys_i(JointAxis, axis);
        zox_sys_i(TurretMotor, motor);
        zox_sys_i(ClockDelta, clock);
        zox_sys_i(Omega3D, omega);
        zox_sys_o(Alpha3D, alpha);
        const float3 way = float4_rotate_float3(to_parent, float3_sub(up_TargetPosition->value, position->value));
        const float now = turret_part_angle(local->value, axis->value);
        const float left = turret_turn_left(now, turret_angle_to(way, axis->value, is_TurretHead, now));
        const float pull = turret_motor_pull(left, float3_dot(omega->value, axis->value), motor->value, clock->value);
        alpha->value = float3_add(alpha->value, float3_scale(axis->value, pull));
    }
    zox_sys_on_end();
} zoxd_system(turret_aim_system);
