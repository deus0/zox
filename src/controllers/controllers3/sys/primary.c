// a player's primary held: its character uses its action, again and again (TriggerActionA)
void player3d_primary_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        if (!devices_get_pressed(button->value)) {
            continue;
        }
        const entity character = player3_acts_with(world, get_input_action_player(world, e));
        if (character && zox_has(character, TriggerActionA) && !zox_getv(character, TriggerActionA)) {
            zox_setv(character, TriggerActionA, 1);
        }
    }
    zox_sys_on_end();
} zoxd_system(player3d_primary_system);
