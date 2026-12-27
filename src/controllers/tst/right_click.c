// tst: right_click, a player's use and primary on bare entities: its actions pressed, no device
//  - use pressed (use_pressed_event) tells a character that uses things to (TriggerActionB), once a press
//  - one without it is left as it was (zeland's bear crashed, 2026-12-26)
//  - primary held (player3d_primary_system) attacks (TriggerActionA) again and again, let go it stops
//  - neither does anything not playing, held still (DisableMovement) or with the camera free
//  - run: bash bsh/tst.sh right_click
static entity zox_tst_rc_action(ecs* world, entity actions, entity kind) {
    const entity e = zox_new();
    zox_add_id(e, kind);
    zox_setv(e, ZeviceButton, 0);
    zox_set_parent(world, e, actions);
    return e;
}

// what a press of both, or neither, does to the character: bit 1 attacks, bit 2 uses
static byte zox_tst_rc_does(ecs* world, entity character, entity primary, entity use, byte pressed) {
    zox_setv(primary, ZeviceButton, process_input_button(0, pressed));
    zox_remove(use, KeyDown);
    if (pressed) {
        zox_add(use, KeyDown);
    }
    zox_run(world, zox_id(player3d_primary_system));
    const byte does = zox_getv(character, TriggerActionA) |
        (zox_has(character, TriggerActionB) && zox_getv(character, TriggerActionB) ? 2 : 0);
    zox_setv(character, TriggerActionA, 0);
    if (zox_has(character, TriggerActionB)) {
        zox_setv(character, TriggerActionB, 0);
    }
    return does;
}

static void zox_tst_right_click_check(ecs* world) {
    const entity player = zox_new(), actions = zox_new(), camera = zox_new(), character = zox_new();
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_add(actions, InputActions);
    zox_set_parent(world, actions, player);
    const entity primary = zox_tst_rc_action(world, actions, zox_id(ActionPrimary));
    const entity use = zox_tst_rc_action(world, actions, zox_id(ActionUse));
    zox_setv(camera, CameraState, zox_camera_state_third_person);
    zox_set_link(world, player, CameraLink, camera);
    zox_add(character, Character3);
    zox_setv(character, TriggerActionA, 0);
    zox_set_link(world, player, CharacterLink, character);
    zox_tst_check(zox_tst_rc_does(world, character, primary, use, 1) == 1 && !zox_has(character, TriggerActionB),
        "a character that uses nothing was told to");
    zox_setv(character, TriggerActionB, 0);
    zox_tst_check(zox_tst_rc_does(world, character, primary, use, 1) == 3, "a press of both didn't reach the character");
    zox_tst_check(zox_tst_rc_does(world, character, primary, use, 0) == 0, "both let go, it still acts");
    // held, no new press: it attacks on, uses nothing
    zox_setv(primary, ZeviceButton, process_input_button(process_input_button(0, 1), 1));
    zox_run(world, zox_id(player3d_primary_system));
    zox_tst_check(zox_getv(character, TriggerActionA) && !zox_getv(character, TriggerActionB), "primary held: attacks [%i], uses [%i]",
        zox_getv(character, TriggerActionA), zox_getv(character, TriggerActionB));
    zox_setv(character, TriggerActionA, 0);
    zox_setv(player, PlayerState, zox_player_state_paused);
    zox_tst_check(!zox_tst_rc_does(world, character, primary, use, 1), "paused, it acts");
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_add(character, DisableMovement);
    zox_tst_check(!zox_tst_rc_does(world, character, primary, use, 1), "held still, it acts");
    zox_remove(character, DisableMovement);
    zox_setv(camera, CameraState, zox_camera_state_free);
    zox_tst_check(!zox_tst_rc_does(world, character, primary, use, 1), "the camera free, it acts");
    // a 2D game's character uses too, whatever its camera
    zox_remove(character, Character3);
    zox_add(character, Character2D);
    zox_tst_check(zox_tst_rc_does(world, character, primary, use, 1) == 2, "a 2D character's use didn't reach it");
    zox_delete(player);
    zox_delete(camera);
    zox_delete(character);
}
