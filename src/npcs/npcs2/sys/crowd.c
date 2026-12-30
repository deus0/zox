#define crowd2_room 0.4f        // of their widths, how close two may come
#define crowd2_push 2.0f        // of its walk, when they're in one place
#define crowd2_player 4.0f      // a player's push, of another's: a crowd doesn't press one onto it

// how much another beside it pushes it off, all of it when they're in one place
static float2 crowd2_off(float2 at, float2 other, float room, byte first) {
    const float2 off = float2_sub(at, other);
    const float distance = float2_length(off);
    if (distance >= room) {
        return float2_zero;
    }
    if (distance < 0.001f) {
        return (float2) { first ? -1 : 1, 0 };
    }
    const float push = (1 - distance / room) / distance;
    return (float2) { off.x * push, off.y * push };
}

// 2D characters keep off each other, a player's most, who isn't pushed
//  - each looks at all of them: fine for a hundred, a thousand need a grid
void character2_crowd_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_query();
    entity prey[max_players];
    const int playing = get_npc2_prey(world, prey);
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(Scale1);
    zox_sys_in(CharacterSpeed);
    zox_sys_out(Acceleration2D);
    for (int i = 0; playing && i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        zox_sys_i(Scale1, scale);
        zox_sys_i(CharacterSpeed, speed);
        zox_sys_o(Acceleration2D, acceleration);
        float2 off = float2_zero;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position2);
            zox_sys_in_2(Scale1);
            const float much = it2.count && zox_has(it2.entities[0], PlayerCharacter2) ? crowd2_player : 1;
            for (int j = 0; j < it2.count; j++) {
                zox_sys_e_2();
                zox_sys_i_2(Position2, position2);
                zox_sys_i_2(Scale1, scale2);
                if (e2 != e) {
                    const float2 push = crowd2_off(position->value, position2->value, (scale->value + scale2->value) * crowd2_room, e < e2);
                    off.x += push.x * much;
                    off.y += push.y * much;
                }
            }
        }
        zox_sys_query_end();
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const float tile = zox_valid(terrain) ? zox_getv(terrain, Scale1) : 1;
        const float push = walk_tiles2 * tile * speed->value * friction2D * crowd2_push;
        acceleration->value.x += off.x * push;
        acceleration->value.y += off.y * push;
    }
    zox_sys_on_end();
} zoxd_system(character2_crowd_system);
