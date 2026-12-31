// a jump's arc: heavier going up, its button let go, or coming down (zox_jump_rise_weight and the rest: a game's, none without)
//  - and how long it's been off the ground (AirTime), for a late jump
void jump_weight_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Grounded);
    zox_sys_in(Velocity3D);
    zox_sys_in(Gravity3D);
    zox_sys_in(Jump);
    zox_sys_out(Acceleration3D);
    zox_sys_out(AirTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Grounded, grounded);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Gravity3D, gravity);
        zox_sys_o(Acceleration3D, acceleration);
        zox_sys_o(AirTime, air);
        air->value = grounded->value ? 0 : air->value + (float) zox_delta_time;
        if (grounded->value || zox_has(e, InWater) || (zox_has(e, FlyMode) && zox_getv(e, FlyMode))) {
            continue;
        }
        const byte rises = float3_dot(velocity->value, gravity->value) < 0;
        const byte jumped = Jump_ && !Jump_[i].value;
        const float weight = !rises ? zox_jump_fall_weight : (!jumped ? 0 : zox_has(e, JumpLetGo) ? zox_jump_let_go_weight : zox_jump_rise_weight);
        acceleration->value = float3_add(acceleration->value, float3_scale(gravity->value, weight));
    }
    zox_sys_on_end();
} zoxd_system(jump_weight_system);
