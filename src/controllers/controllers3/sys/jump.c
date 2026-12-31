// a player jumps on the ground, swims in water (held, a stroke a frame), as npcs do
//  - a tap is kept on its action for jump_press_kept (JumpPressed, eve/jump.c): one just before it lands, or as it's still
//    landing, jumped only if the button was held till it could (tst jump_tap)
#define jump_press_kept 0.2     // seconds
void player3d_jump_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    zox_sys_in(JumpPressed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const byte tapped = JumpPressed_ && zox_current_time < JumpPressed_[i].value + jump_press_kept;
        const entity character = zox_get_link(world, get_input_action_player(world, e), CharacterLink);
        const byte jumps = (tapped || devices_get_pressed(button->value)) && get_character_can_jump(world, character);
        if (jumps) {
            zox_add(character, TriggerJump);
        }
        // its button let go of on the way up: it jumps no higher (zox_jump_let_go_weight)
        if (!devices_get_pressed(button->value) && zox_valid(character) && zox_has(character, Jump) && !zox_has(character, JumpLetGo)) {
            zox_add(character, JumpLetGo);
        }
        // jumped, or too long ago
        if (JumpPressed_ && (jumps || !tapped)) {
            zox_remove(e, JumpPressed);
        }
    }
    zox_sys_on_end();
} zoxd_system(player3d_jump_system);
