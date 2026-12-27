// tst: walk_inputs, a player's run, crouch and move on bare entities: its actions held or pressed, no device
//  - run held it runs (Running), let go it doesn't; crouch held its skeleton crouches (CrouchState's bit 1), pressing
//    the toggle turns bit 2 on, then off, whatever's held
//  - moved it wants to go that way (MoveDirection): its stick's x points left, its move's right
//  - none of it not playing, held still (DisableMovement) or with the camera free; then it wants nothing
//  - run: bash bsh/tst.sh walk_inputs
static entity zox_tst_wi_actions;

static entity zox_tst_wi_action(ecs* world, entity kind) {
    const entity e = zox_new();
    zox_add_id(e, kind);
    zox_set_parent(world, e, zox_tst_wi_actions);
    return e;
}

static void zox_tst_wi_hold(ecs* world, entity button, byte held, entity reader) {
    zox_setv(button, ZeviceButton, process_input_button(0, held));
    zox_run(world, reader);
}

static void zox_tst_walk_inputs_check(ecs* world) {
    const entity player = zox_new(), camera = zox_new(), character = zox_new(), skeleton = zox_new();
    zox_tst_wi_actions = zox_new();
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_add(zox_tst_wi_actions, InputActions);
    zox_set_parent(world, zox_tst_wi_actions, player);
    const entity move = zox_tst_wi_action(world, zox_id(ActionMove)), run = zox_tst_wi_action(world, zox_id(ActionRun));
    const entity crouch = zox_tst_wi_action(world, zox_id(ActionCrouch));
    const entity toggle = zox_tst_wi_action(world, zox_id(ActionCrouchToggle));
    zox_setv(camera, CameraState, zox_camera_state_first_person);
    zox_add(character, Character3);
    zox_setv(character, MoveDirection, float3_zero);
    zox_setv(character, FaceDirection, float3_zero);
    zox_setv(character, Rotation3D, quaternion_identity);
    zox_set_link(world, character, CameraLink, camera);
    zox_set_link(world, player, CharacterLink, character);
    zox_setv(skeleton, CrouchState, 0);
    zox_set_link(world, character, SkeletonLink, skeleton);
    const entity runs = zox_id(player3d_run_system), crouches = zox_id(player3d_crouch_system), moves = zox_id(player3d_move_system);
    zox_tst_wi_hold(world, run, 1, runs);
    zox_tst_check(zox_has(character, Running), "run held, it doesn't run");
    zox_tst_wi_hold(world, run, 0, runs);
    zox_tst_check(!zox_has(character, Running), "run let go, it still runs");
    // the toggle by its press alone, the held key's bit left alone
    zox_tst_wi_hold(world, crouch, 1, crouches);
    zox_tst_check(zox_getv(skeleton, CrouchState) == 1, "crouch held: CrouchState [%i]", zox_getv(skeleton, CrouchState));
    zox_add(toggle, KeyDown);
    zox_tst_check(zox_getv(skeleton, CrouchState) == 3, "toggled too: CrouchState [%i]", zox_getv(skeleton, CrouchState));
    zox_tst_wi_hold(world, crouch, 0, crouches);
    zox_tst_check(zox_getv(skeleton, CrouchState) == 2, "the held let go: CrouchState [%i]", zox_getv(skeleton, CrouchState));
    zox_remove(toggle, KeyDown);
    zox_add(toggle, KeyDown);
    zox_tst_check(!zox_getv(skeleton, CrouchState), "toggled again: CrouchState [%i]", zox_getv(skeleton, CrouchState));
    zox_setv(move, ZeviceStick, ((float2) { 0.5f, 0 }));
    zox_run(world, moves);
    const float3 left = zox_getv(character, MoveDirection);
    zox_setv(move, ZeviceStick, ((float2) { -0.5f, 0 }));
    zox_run(world, moves);
    const float3 right = zox_getv(character, MoveDirection);
    zox_tst_check(fabsf(fabsf(left.x) - 0.5f) < 0.001f && fabsf(left.x + right.x) < 0.001f, "pushed left it went [%.2f], right [%.2f]",
        left.x, right.x);
    const char* names[] = { "paused", "held still", "the camera free" };
    for (byte i = 0; i < 3; i++) {
        zox_setv(player, PlayerState, i == 0 ? zox_player_state_paused : zox_player_state_playing);
        zox_set_tag(character, DisableMovement, i == 1);
        zox_setv(camera, CameraState, i == 2 ? zox_camera_state_free : zox_camera_state_first_person);
        zox_tst_wi_hold(world, run, 1, runs);
        zox_tst_wi_hold(world, crouch, 1, crouches);
        zox_remove(toggle, KeyDown);
        zox_add(toggle, KeyDown);
        zox_run(world, moves);
        zox_tst_check(!zox_has(character, Running) && !zox_getv(skeleton, CrouchState) &&
            float3_length(zox_getv(character, MoveDirection)) == 0, "%s, its inputs did something", names[i]);
    }
    zox_delete(player);
    zox_delete(camera);
    zox_delete(character);
    zox_delete(skeleton);
}
