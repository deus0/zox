// a character's speed stat onto it (CharacterSpeed), as it changes (made, a level, gear, a debuff): the move, below stats,
//  scales by it, a player's and an npc's the same
void character_speed_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(StatValue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(StatValue, stat);
        const entity character = zox_get_parent(world, e);
        const float speed = float_max(0.1f, stat->value);
        if (zox_valid(character) && zox_has(character, CharacterSpeed) && zox_getv(character, CharacterSpeed) != speed) {
            zox_setv(character, CharacterSpeed, speed);
        }
    }
    zox_sys_on_end();
} zoxd_system(character_speed_system);
