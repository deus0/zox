// a player's crouch held: its skeleton bends to it (CrouchState's bit 1, bones/sys/arm_control.c)
void player3d_crouch_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity skeleton = player3_crouches(world, get_input_action_player(world, e));
        if (skeleton) {
            const byte held = !!devices_get_pressed(button->value);
            zox_setm(skeleton, CrouchState, (zox_getv(skeleton, CrouchState) & ~1) | held);
        }
    }
    zox_sys_on_end();
} zoxd_system(player3d_crouch_system);
