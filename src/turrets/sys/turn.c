// A turret's parts turned about their hinges by the torque on them (Alpha3D, spent), stopped dead at their limits
void turret_turn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(JointAxis);
    zox_sys_in(JointLimits);
    zox_sys_in(ClockDelta);
    zox_sys_out(Alpha3D);
    zox_sys_out(Omega3D);
    zox_sys_out(LocalRotation3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(JointAxis, axis);
        zox_sys_i(JointLimits, limits);
        zox_sys_i(ClockDelta, clock);
        zox_sys_o(Alpha3D, alpha);
        zox_sys_o(Omega3D, omega);
        zox_sys_o(LocalRotation3D, local);
        const float spin = float3_dot(omega->value, axis->value) + float3_dot(alpha->value, axis->value) * clock->value;
        const float turned = turret_part_angle(local->value, axis->value) + spin * clock->value;
        const byte is_round = limits->value.y - limits->value.x > 1.999f * (float) M_PI;
        const float kept = is_round ? turned : clampf(turned, limits->value.x, limits->value.y);
        local->value = quaternion_from_axis_angle(axis->value, kept);
        omega->value = float3_scale(axis->value, kept == turned ? spin : 0);
        alpha->value = float3_zero;
    }
    zox_sys_on_end();
} zoxd_system(turret_turn_system);
