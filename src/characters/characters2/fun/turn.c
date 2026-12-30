// from above, a character turns its picture's top to where it walks, by a torque; stood still it stops turning
void turn_character2(ecs* world, entity e, float2 wants, float steps) {
    float spin = 0;
    if (wants.x || wants.y) {
        const float left = -atan2f(wants.y, wants.x) - zox_getv(e, Rotation2);
        spin = atan2f(sinf(left), cosf(left)) * float_min(turn_rate2, steps);     // the short way round
    }
    Alpha2D* torque = zox_getm(e, Alpha2D);
    torque->value += (spin - zox_getv(e, Torque2D)) * float_min(turn_grip2, steps);
}
