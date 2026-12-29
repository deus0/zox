// a copy with a body goes by pushes, as whatever moves one does (doc/modules/physics.md)
void share_steer_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SteerTo);
    zox_sys_out(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_out(Acceleration3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SteerTo, to);
        zox_sys_o(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_o(Acceleration3D, acceleration);
        const share_steering by = share_steer_by(world, e, &to->value, position->value, zox_current_time);
        if (by.put) {
            const float height = position->value.y;
            position->value = share_steer_place(&to->value, position->value, by.off);
            position->value.y = zox_has(e, HeightItself) ? height : position->value.y;
        }
        acceleration->value = float3_add(acceleration->value, share_steer_force(world, e, &to->value, by, velocity->value));
        share_steer_turn(world, e, &to->value);
    }
    zox_sys_on_end();
} zoxd_system(share_steer_system);

// one with none is moved
void share_steer_bare_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SteerTo);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SteerTo, to);
        zox_sys_o(Position3D, position);
        const share_steering by = share_steer_by(world, e, &to->value, position->value, zox_current_time);
        if (by.put) {
            position->value = share_steer_place(&to->value, position->value, by.off);
        } else {
            position->value = float3_add(position->value, float3_scale(by.velocity, (float) zox_delta_time));
        }
        share_steer_turn(world, e, &to->value);
    }
    zox_sys_on_end();
} zoxd_system(share_steer_bare_system);
