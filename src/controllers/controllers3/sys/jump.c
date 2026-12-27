// a player jumps on the ground, swims in water (held, a stroke a frame), as npcs do
//  - a tap is kept on its action for jump_press_kept (JumpPressed, eve/jump.c): one just before it lands, or as it's still
//    landing, jumped only if the button was held till it could (tst jump_tap)
#define jump_press_kept 0.2     // seconds
void player3d_jump_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    zox_sys_out(JumpPressed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const byte tapped = JumpPressed_ && zox_current_time < JumpPressed_[i].value + jump_press_kept;
        if (JumpPressed_ && !tapped) {
            zox_remove(e, JumpPressed);
        }
        const entity character = zox_get_link(world, get_input_action_player(world, e), CharacterLink);
        if ((!tapped && !devices_get_pressed(button->value)) || !zox_valid(character) || !zox_has(character, JumpState) ||
            zox_has(character, DisableMovement))
        {
            continue;
        }
        if (!zox_getv(character, CanJump) && !zox_has(character, InWater)) {
            // its landing's counted in frames, slow ones would outlast the tap
            if (tapped && zox_getv(character, LandState) >= land_state_active) {
                JumpPressed_[i].value = zox_current_time;
            }
            continue;
        }
        zox_setv(character, JumpState, jump_state_trigger);
        if (tapped) {
            zox_remove(e, JumpPressed);
        }
    }
    zox_sys_on_end();
} zoxd_system(player3d_jump_system);
