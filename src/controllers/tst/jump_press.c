// tst: jump_press, a player's jump action and a character that falls on bare entities, player3d_jump_system run by itself
//  - a press is kept on the action (jump_pressed_event), any character that jumps needs nothing for it: a 2D one
//    (set_character2_jumper) couldn't jump, the press was kept on 3D ones (zixel, 2026-12-28)
//  - standing it jumps, once for a press; in the air it doesn't
//  - tapped before its landing's over, the tap is kept and jumps once it is; a tap from long before is gone
//  - run: bash bsh/tst.sh jump_press
static byte zox_tst_jp_jumped(ecs* world, entity e) {
    zox_run(world, zox_id(player3d_jump_system));
    return zox_has(e, Jump) && zox_getv(e, Jump) > 0;
}

static void zox_tst_jump_press_check(ecs* world) {
    const entity player = zox_new(), actions = zox_new(), action = zox_new(), e = zox_new();
    zox_add(actions, InputActions);
    zox_set_parent(world, actions, player);
    zox_add(action, ActionJump);
    zox_setv(action, ZeviceButton, 0);
    zox_set_parent(world, action, actions);
    zox_set_link(world, player, CharacterLink, e);
    set_character2_jumper(world, e, 1);
    zox_setv(e, Grounded, ground_state_air);
    zox_add(action, KeyDown);       // tapped, let go
    zox_tst_check(!zox_tst_jp_jumped(world, e), "it jumped in the air");
    zox_setv(e, Grounded, ground_state_grounded);
    zox_tst_check(zox_tst_jp_jumped(world, e), "its jump was pressed, it didn't jump");
    zox_remove(e, Jump);
    zox_tst_check(!zox_tst_jp_jumped(world, e), "one press jumped twice");
    // landing, tapped long before it landed, then just before
    for (byte kept = 0; kept < 2; kept++) {
        zox_setv(e, Jump, -zox_jump_land_time2 / 2);
        zox_setv(action, JumpPressed, zox_current_time - jump_press_kept * (kept ? 0.5 : 2));
        zox_tst_check(!zox_tst_jp_jumped(world, e), "it jumped, its landing not over");
        zox_tst_check(zox_has(action, JumpPressed) == kept, "landing, a tap from [%s] was [%s]", kept ? "just before" : "long before",
            kept ? "dropped" : "kept");
        zox_setv(e, Jump, -zox_jump_land_time2 * 2);
        zox_tst_check(zox_tst_jp_jumped(world, e) == kept, "landed, a tap from [%s] [%s]", kept ? "just before" : "long before",
            kept ? "didn't jump" : "jumped");
    }
    zox_delete(player);
    zox_delete(e);
}
