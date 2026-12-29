float zox_jump_power = 6.0f;

// a jump pushes against its gravity (physics3_up, any direction: a gravity cube's flip), +y without one, after its
//  crouch (Jump over zox_jump_time: the crouch's time left)
void jump_force_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_begin();
    zox_sys_out(Acceleration3D);
    zox_sys_out(Jump);
    zox_sys_in(Gravity3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Acceleration3D, acc);
        zox_sys_o(Jump, jump);
        if (jump->value <= 0 || delta_time <= 0) {     // a stopped clock: a share of no time isn't a number, and its place wasn't after
            continue;
        }
        if (jump->value > zox_jump_time) {
            jump->value = fmax(zox_jump_time, jump->value - delta_time);
            continue;
        }
        const float dt = fmin(delta_time, jump->value);
        const float3 up = physics3_up(Gravity3D_ ? Gravity3D_[i].value : float3_zero);
        acc->value = float3_add(acc->value, float3_scale(up, (zox_jump_power / zox_jump_time) * (dt / delta_time)));
        jump->value = fmax(0, jump->value - delta_time);
    }
    zox_sys_on_end();
} zoxd_system(jump_force_system);
