// its last jump is over: it landed, a 2D one a moment ago
static inline byte is_jump_over(ecs* world, entity c, double jump) {
    return jump < (zox_has(c, Gravity2D) ? -zox_jump_land_time2 : 0);
}

// in water always (it swims), else on the ground with its last jump over; not one held still, nor one nothing pushes up (a 2D
//  one seen from above, it has no gravity)
static inline byte get_character_can_jump(ecs* world, entity c) {
    if (!zox_valid(c) || zox_has(c, DisableMovement) || !(zox_has(c, Acceleration3D) || zox_has(c, Gravity2D))) {
        return 0;
    }
    return zox_has(c, InWater) || (zox_has(c, Grounded) && zox_getv(c, Grounded) &&
        (!zox_has(c, Jump) || is_jump_over(world, c, zox_getv(c, Jump))));
}
