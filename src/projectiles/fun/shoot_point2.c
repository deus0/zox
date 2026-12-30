// the way a 2D user faces, where its picture's top points
float2 user_way2(ecs* world, entity user) {
    const float turned = zox_getv(user, Rotation2);     // clockwise, 0 to the right
    return (float2) { cosf(turned), -sinf(turned) };
}

// where a 2D user fires from and which way: its middle, at who it's after (Target), else the way it faces
void user_shoot_point2(ecs* world, entity user, float2* position, float2* way) {
    *position = zox_getv(user, Position2);
    const entity target = zox_has(user, Target) ? zox_getv(user, Target) : 0;
    if (zox_valid(target) && zox_has(target, Position2)) {
        const float2 to = float2_sub(zox_getv(target, Position2), *position);
        const float distance = float2_length(to);
        if (distance > 0) {
            *way = (float2) { to.x / distance, to.y / distance };
            return;
        }
    }
    *way = user_way2(world, user);
}
