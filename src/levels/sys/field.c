// what's in a field weighs nothing and is carried at its push, a body or a crate. Two fields over each other: the first that has it
#define level_field_pull 5.0f       // a second: how quick it's brought to that

void level_field_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(Gravity3D);
    zox_sys_out(Acceleration3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Gravity3D, gravity);
        zox_sys_o(Acceleration3D, acceleration);
        byte carried = 0;
        zox_each_begin(LevelPush);
            const float3 off = float3_sub(position->value, zox_getv(e, Position3D)), half = zox_getv(e, Bounds3D);
            const byte in = fabsf(off.x) < half.x && fabsf(off.y) < half.y && fabsf(off.z) < half.z;
            if (carried || !in || (zox_has(e, LevelGated) && !zox_has(e, LevelPowered))) {
                continue;
            }
            carried = 1;
            const float3 pull = float3_scale(float3_sub(zox_getv(e, LevelPush), velocity->value), level_field_pull);
            acceleration->value = float3_add(acceleration->value, float3_sub(pull, gravity->value));
        zox_each_end();
    }
    zox_sys_on_end();
} zoxd_system(level_field_system);
