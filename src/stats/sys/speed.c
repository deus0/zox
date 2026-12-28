// a stat's multiplier by the debuffs on its user (StatMultiplier, its system's query): 1 with none
static float stat_multiplier(iter* it, entity user, entity stat) {
    zox_sys_world();
    zox_sys_query_or(1);
    float multiplier = 1;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(StatMultiplier);
        for (int j = 0; j < it2.count; j++) {
            zox_sys_e_2();
            zox_sys_i_2(StatMultiplier, times);
            if (zox_get_parent(world, e2) == user && is_realm_stat_of(world, stat, zox_get_link(world, e2, StatLink))) {
                multiplier *= times->value;
            }
        }
    }
    zox_sys_query_end();
    return multiplier;
}

// a character's speed stat onto it (CharacterSpeed), as it changes (made, a level, gear, a debuff): the move, below stats,
//  scales by it, a player's and an npc's the same
//  - its debuffs' multipliers only here, never in the stat itself: one gone or a level more leaves nothing to put right
void character_speed_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(StatValue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(StatValue, stat);
        const entity character = zox_get_parent(world, e);
        const float speed = float_max(0.1f, stat->value * stat_multiplier(it, character, e));
        if (zox_valid(character) && zox_has(character, CharacterSpeed) && zox_getv(character, CharacterSpeed) != speed) {
            zox_setv(character, CharacterSpeed, speed);
        }
    }
    zox_sys_on_end();
} zoxd_system(character_speed_system);
