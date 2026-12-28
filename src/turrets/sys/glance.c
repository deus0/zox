// A turret with no target looks slowly (TargetPosition) to one side and the other, a little off its surface
#define turret_glance_wide 1.2f     // radians either side
#define turret_glance_rate 0.5f     // radians of its sway a second

void turret_glance_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_out(TargetPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, target);
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_o(TargetPosition, aim);
        if (target->value) {
            continue;
        }
        // each by its place, so a row of them don't sway as one
        const float3 p = position->value;
        const double time = clock_time_of(world, zox_get_parent(world, zox_get_link(world, e, ChunkLink)));
        const float turn = turret_glance_wide * sinf((float) fmod(time * turret_glance_rate, 2 * M_PI) + 1.7f * (p.x + p.y + p.z));
        const float3 way = { -sinf(turn), cosf(turn), 0.15f };
        aim->value = float3_add(p, float4_rotate_float3(rotation->value, way));
    }
    zox_sys_on_end();
} zoxd_system(turret_glance_system);
