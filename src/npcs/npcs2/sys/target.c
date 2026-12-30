// an npc2 goes for the nearest player's character
void npc2_target_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    entity prey[max_players];
    const int count = get_npc2_prey(world, prey);
    zox_sys_begin();
    zox_sys_out(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Target, target);
        const entity body = zox_get_parent(world, e);
        target->value = 0;
        float nearest = FLT_MAX;
        for (int j = 0; j < count && zox_valid(body); j++) {
            const float distance = float2_distance(zox_getv(body, Position2), zox_getv(prey[j], Position2));
            if (distance < nearest) {
                nearest = distance;
                target->value = prey[j];
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(npc2_target_system);
