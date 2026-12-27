// a player's run held: its character runs (Running); crouching it's slow all the same (character3_move_system)
//  - a headset's walk has the one speed, only flying it runs (movement.c)
void player3d_run_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity character = player3_walks(world, get_input_action_player(world, e));
        const byte runs = !!devices_get_pressed(button->value);
        if (character && !player3_xr_walks(world, character) && runs != zox_has(character, Running)) {
            zox_set_tag(character, Running, runs);
        }
    }
    zox_sys_on_end();
} zoxd_system(player3d_run_system);
