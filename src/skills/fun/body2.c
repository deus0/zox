#define body2_part 0.35f      // of a picture's width from its middle, what a hit meets
#define body2_widest 4.0f     // tiles, half the widest body there is
#define body2_most 256        // looked at, at most

float body2_radius(ecs* world, entity e) {
    return zox_has(e, Scale1) ? zox_getv(e, Scale1) * body2_part : 0;
}

// not who hits nor who's with them, and with health left
byte body2_hurts(ecs* world, entity user, entity e) {
    if (e == user || zox_has(e, Dead) || combat_allies(world, user, e)) {
        return 0;
    }
    const entity health = zox_get_child_by_id(world, e, zox_id(StatHealth));
    return zox_valid(health) && zox_getv(health, StatValue) > 0;
}
