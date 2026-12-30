// how far along a frame's move a shot meets a body, 0 to 1, over 1 if it doesn't
static float projectile2_meets(float2 from, float2 move, float2 at, float reach) {
    const float2 to = float2_sub(at, from);
    const float length2 = move.x * move.x + move.y * move.y;
    const float along = length2 > 0 ? clampf((to.x * move.x + to.y * move.y) / length2, 0, 1) : 0;
    const float2 off = { to.x - move.x * along, to.y - move.y * along };
    return off.x * off.x + off.y * off.y < reach * reach ? along : 2;
}

// 2D projectiles hit the first body on their frame's move, however fast, and are gone (projectile_hit_system's, by the chunks' lists)
void projectile2_hit_system(iter* it) {
    zox_sys_on_begin();
    const float delta = float_min(zox_delta_time, 0.1f);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(Velocity2D);
    zox_sys_in(Scale1);
    zox_sys_in(Damage);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        zox_sys_i(Velocity2D, velocity);
        zox_sys_i(Scale1, scale);
        zox_sys_i(Damage, damage);
        const entity user = zox_get_link(world, e, ProjectileUser), terrain = zox_get_link(world, e, TerrainLink);
        if (!zox_valid(user) || !zox_valid(terrain)) {
            continue;
        }
        const float2 move = { velocity->value.x * delta, velocity->value.y * delta };
        const float2 middle = { position->value.x + move.x / 2, position->value.y + move.y / 2 };
        entity bodies[body2_most], hit = 0;
        const int count = find_bodies2_near(world, terrain, middle,
            float2_length(move) / 2 + body2_widest * zox_getv(terrain, Scale1), bodies, body2_most);
        float first = 1;
        for (int j = 0; j < count; j++) {
            const float along = projectile2_meets(position->value, move, zox_getv(bodies[j], Position2), body2_radius(world, bodies[j]) + scale->value / 2);
            if (along <= first && body2_hurts(world, user, bodies[j])) {
                first = along;
                hit = bodies[j];
            }
        }
        if (hit) {
            const float speed = float_max(float2_length(velocity->value), 0.001f);
            skill_hit_character(world, zox_get_link(world, e, ProjectileSkill), user, hit, damage->value,
                (float3) { velocity->value.x / speed, velocity->value.y / speed, 0 });
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(projectile2_hit_system);
