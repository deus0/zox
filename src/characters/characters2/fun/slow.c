// a character slowed to a part of its speed for some seconds, slowed again it's by the slower for the longer
void slow_character2(ecs* world, entity e, float2 slow) {
    if (zox_has(e, Slowed)) {
        const float2 now = zox_getv(e, Slowed);
        slow = (float2) { float_min(slow.x, now.x), float_max(slow.y, now.y) };
    }
    zox_setv(e, Slowed, slow);
}

// of a player's walk, as it's slowed
float character2_speed(ecs* world, entity e) {
    return zox_getv(e, CharacterSpeed) * (zox_has(e, Slowed) ? zox_getv(e, Slowed).x : 1);
}
