#define npc2_wakes 2.0f     // seconds till it goes at its full speed, slowly at first

#define npc2_held 0.5f      // of the speed it asks for, slower than this its way there is looked at

// an npc2 has its body go straight at its target till it's there, and stand without one
//  - held up by solid tiles it goes round them, always by the same side
void npc2_chase_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_in(MoveToBuffer);
    zox_sys_in(ClockTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, target);
        zox_sys_i(MoveToBuffer, buffer);
        zox_sys_i(ClockTime, awake);
        const entity body = zox_get_parent(world, e);
        if (!zox_valid(body) || !zox_has(body, Movement2)) {
            continue;
        }
        float2 way = float2_zero;
        if (zox_valid(target->value)) {
            const float2 to = float2_sub(zox_getv(target->value, Position2), zox_getv(body, Position2));
            const float distance = float2_length(to);
            const float woken = float_min(1, awake->value / npc2_wakes);
            if (distance > buffer->value && distance > 0) {
                way = (float2) { to.x / distance * woken * woken, to.y / distance * woken * woken };
                const entity terrain = zox_get_link(world, body, TerrainLink);
                const float2 v = zox_getv(body, Velocity2D);
                const float walk = zox_valid(terrain) && zox_has(body, CharacterSpeed) ? walk_tiles2 * zox_getv(terrain, Scale1) * character2_speed(world, body) : 0;
                if (v.x * way.x + v.y * way.y < npc2_held * walk * (way.x * way.x + way.y * way.y)) {
                    way = find_way2(world, body, way, body & 1);
                }
            }
        }
        zox_getm(body, Movement2)->value = way;     // its own body's, no other writes it
    }
    zox_sys_on_end();
} zoxd_system(npc2_chase_system);
