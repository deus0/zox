// tst: jump_press, a player's jump action and a character that falls on bare entities, player3d_jump_system run by itself
//  - a press is kept on the action (jump_pressed_event), any character that jumps needs nothing for it: a 2D one
//    (set_character2_jumper) couldn't jump, the press was kept on 3D ones (zixel, 2026-12-28)
//  - standing, it's told to jump, once for a press; in the air it isn't
//  - tapped before it lands, it's kept however long the landing's frames take (tst jump_tap at 30 frames a second: 5 of
//    them were longer than a tap is kept); a tap from long before is gone
//  - run: bash bsh/tst.sh jump_press
static void zox_tst_jump_press_check(ecs* world) {
    const entity player = zox_new(), actions = zox_new(), action = zox_new(), e = zox_new();
    zox_add(actions, InputActions);
    zox_set_parent(world, actions, player);
    zox_add(action, ActionJump);
    zox_setv(action, ZeviceButton, 0);
    zox_set_parent(world, action, actions);
    zox_set_link(world, player, CharacterLink, e);
    set_character2_jumper(world, e, 1);
    zox_add(action, KeyDown);       // tapped, let go
    zox_run(world, zox_id(player3d_jump_system));
    zox_tst_check(zox_getv(e, JumpState) == jump_state_none, "it was told to jump in the air");
    zox_setv(e, CanJump, 1);
    zox_run(world, zox_id(player3d_jump_system));
    zox_tst_check(zox_getv(e, JumpState) == jump_state_trigger, "its jump was pressed, it's in jump state [%i]", zox_getv(e, JumpState));
    zox_setv(e, JumpState, jump_state_none);
    zox_run(world, zox_id(player3d_jump_system));
    zox_tst_check(zox_getv(e, JumpState) == jump_state_none, "one press jumped twice");
    // landing, tapped long before it landed, then just before
    zox_setv(e, CanJump, 0);
    zox_setv(e, LandState, land_state_active);
    for (byte kept = 0; kept < 2; kept++) {
        zox_setv(action, JumpPressed, zox_current_time - jump_press_kept * (kept ? 0.5 : 2));
        zox_run(world, zox_id(player3d_jump_system));
        const byte has = zox_has(action, JumpPressed);
        zox_tst_check(has == kept && (!kept || zox_getv(action, JumpPressed) == zox_current_time), "landing, a tap from [%s] was [%s]",
            kept ? "just before" : "long before", has ? "kept, running out" : "dropped");
    }
    zox_delete(player);
    zox_delete(e);
}
