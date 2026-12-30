// a character uses what it has as soon as it's ready: what shoots or strikes with someone to go for (its Target), a cut whoever's
//  there, what summons always. None while its player isn't playing
void auto_actions_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, target);
        const entity player = zox_get_link(world, e, PlayerLink);
        if (zox_has(e, Dead) || (zox_valid(player) && zox_getv(player, PlayerState) != zox_player_state_playing)) {
            continue;
        }
        iter children = zox_children(world, e);
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                const entity skill = children.entities[j];
                const byte summons = zox_has(skill, SkillSummons);
                if ((!summons && !zox_has(skill, Skill)) || !zox_has(skill, ActivateBegin) || timer_busy(world, skill)) {
                    continue;
                }
                if (summons || (zox_has(skill, Melee) && !zox_has(skill, SkillStrikes)) || zox_valid(target->value)) {
                    zox_setv(skill, ActivateBegin, zox_dirty_trigger);
                }
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(auto_actions_system);

