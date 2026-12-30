#define character2_faces 0.05f      // of a walk sideways, under it it looks as it did

// a 2D character goes the way it's asked to by forces, as fast as its speed (of a player's walk), its picture facing there: from above
//  it turns, with gravity (seen from the side) it flips
//  - asked each frame: it's cleared as forces are, so nobody asking is standing still
void character2_move_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Movement2);
    zox_sys_in(CharacterSpeed);
    zox_sys_out(Acceleration2D);
    zox_sys_out(FlipX);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Movement2, movement);
        zox_sys_i(CharacterSpeed, speed);
        zox_sys_o(Acceleration2D, acceleration);
        zox_sys_o(FlipX, flip);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const float tile = zox_valid(terrain) ? zox_getv(terrain, Scale1) : 1;
        const float walk = walk_tiles2 * tile * speed->value * (zox_has(e, Slowed) ? zox_getv(e, Slowed).x : 1) * friction2D;
        acceleration->value.x += movement->value.x * walk;
        acceleration->value.y += movement->value.y * walk;
        if (!zox_has(e, Gravity2D)) {
            if (zox_delta_time > 0) {
                turn_character2(world, e, movement->value, 1 / (float) zox_delta_time);
            }
        } else if (float_abs(movement->value.x) > character2_faces) {
            flip->value = movement->value.x < 0;
        }
        movement->value = float2_zero;
    }
    zox_sys_on_end();
} zoxd_system(character2_move_system);
