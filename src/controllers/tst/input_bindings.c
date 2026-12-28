// tst: input_bindings, what a player's actions do to its character and camera, the readers run on bare entities
//  - a bare player with the actions its module gives (spawn_input_actions), each held or pressed by hand, no device
//  - fly: rise and sink push a flying character up and down, a walking, held still or free camera one not
//  - look: pixels or a stick turn its character, the mouse's up and down pitch its eyes; in third person, held still
//      or by a swipe begun on a ui, not
//  - pause: a press pauses the game and plays on, talking it leaves the dialogue instead, in a state change it waits
//  - 2D: the move stick pushes a 2D character, running more, a platformer's faces where it walks
//  - free camera: right button roams it, the keys fly it, the mouse turns it but not a jump of pixels
//  - not here: what binds each key (tst input_actions), the orbit camera (tst orbit_drag), the primary and use presses
//      (tst right_click), the terminal's keys (a map of its own, tst input_actions)
//  - run: bash bsh/tst.sh input_bindings
static entity zox_tst_ib_player(ecs* world, entity* character, entity* camera) {
    const entity player = zox_new();
    zox_add(player, Player);
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_setv(player, PlayerStateDirty, 0);
    spawn_input_actions(world, player);
    *character = zox_new();
    *camera = zox_new();
    zox_setv(*camera, CameraState, zox_camera_state_first_person);
    zox_add(*character, Character3);
    zox_setv(*character, Rotation3D, quaternion_identity);
    zox_setv(*character, FaceDirection, float3_zero);
    zox_set_link(world, *character, CameraLink, *camera);
    zox_set_link(world, player, CameraLink, *camera);
    zox_set_link(world, player, CharacterLink, *character);
    return player;
}

static entity zox_tst_ib_action(ecs* world, entity player, entity tag) {
    const entity action = get_input_action(world, player, tag);
    zox_tst_check(action, "the player has no action [%s]", zox_getn(tag));
    return action;
}

// an action's button held (the way a key's flags are) or not
static void zox_tst_ib_hold(ecs* world, entity action, byte held) {
    zox_setv(action, ZeviceButton, process_input_button(0, held));
}

static void zox_tst_ib_check_fly(ecs* world) {
    entity character, camera;
    const entity player = zox_tst_ib_player(world, &character, &camera);
    const entity rise = zox_tst_ib_action(world, player, zox_id(ActionRise)), sink = zox_tst_ib_action(world, player, zox_id(ActionSink));
    const entity reader = zox_id(player_fly_system);
    zox_setv(character, FlyMode, 1);
    zox_setv(character, Acceleration3D, float3_zero);
    zox_tst_ib_hold(world, rise, 1);
    zox_run(world, reader);
    zox_tst_check(zox_getv(character, Acceleration3D).y > 0, "rise held, flying: pushed [%.2f] up", zox_getv(character, Acceleration3D).y);
    zox_setv(character, Acceleration3D, float3_zero);
    zox_tst_ib_hold(world, rise, 0);
    zox_tst_ib_hold(world, sink, 1);
    zox_run(world, reader);
    zox_tst_check(zox_getv(character, Acceleration3D).y < 0, "sink held, flying: pushed [%.2f] up", zox_getv(character, Acceleration3D).y);
    zox_tst_ib_hold(world, rise, 1);
    zox_setv(character, Acceleration3D, float3_zero);
    zox_run(world, reader);
    zox_tst_check(zox_getv(character, Acceleration3D).y == 0, "rise and sink held, pushed [%.2f] up", zox_getv(character, Acceleration3D).y);
    zox_tst_ib_hold(world, sink, 0);
    const char* names[] = { "walking", "held still", "the camera free" };
    for (byte i = 0; i < 3; i++) {
        zox_setv(character, FlyMode, i != 0);
        zox_set_tag(character, DisableMovement, i == 1);
        zox_setv(camera, CameraState, i == 2 ? zox_camera_state_free : zox_camera_state_first_person);
        zox_run(world, reader);
        zox_tst_check(zox_getv(character, Acceleration3D).y == 0, "%s, rise pushed it [%.2f] up", names[i], zox_getv(character, Acceleration3D).y);
    }
}

// radians its character turned about its up from before, put back
static float zox_tst_ib_turned(ecs* world, entity character, float4 before) {
    const float4 turn = quaternion_rotate(float4_inverse(before), zox_getv(character, Rotation3D));
    zox_setv(character, Rotation3D, before);
    return 2 * atan2f(turn.y, turn.w);
}

static void zox_tst_ib_look(ecs* world, entity look, int2 pixels, float2 stick, entity reader) {
    zox_setv(look, ZevicePointerDelta, pixels);
    zox_setv(look, ZeviceStick, stick);
    zox_run(world, reader);
}

static void zox_tst_ib_check_look(ecs* world) {
    entity character, camera;
    const entity player = zox_tst_ib_player(world, &character, &camera);
    const entity look = zox_tst_ib_action(world, player, zox_id(ActionLook));
    const entity reader = zox_id(player3_rotate_system);
    const entity skeleton = zox_new(), head = zox_new(), eyes = zox_new();
    zox_set_link(world, character, SkeletonLink, skeleton);
    zox_set_link(world, skeleton, HeadBoneLink, head);
    zox_add(eyes, Camera);
    zox_set_parent(world, eyes, head);
    zox_setv(eyes, LocalRotation3D, quaternion_identity);
    const float4 level = zox_getv(eyes, LocalRotation3D);
    const float4 before = zox_getv(character, Rotation3D);
    const byte physics_turn = player_physics_turn;
    player_physics_turn = 0;    // turned at once, not eased by its move
    zox_tst_ib_look(world, look, (int2) { 10, 0 }, float2_zero, reader);
    float turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(turned < 0, "the pointer 10 pixels right turned [%.4f]", turned);
    const float pixels = turned;
    zox_tst_ib_look(world, look, (int2) { 20, 0 }, float2_zero, reader);
    turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(fabsf(turned - 2 * pixels) < 0.001f, "20 pixels turned [%.4f], not twice 10's [%.4f]", turned, pixels);
    zox_tst_ib_look(world, look, int2_zero, (float2) { 0.5f, 0 }, reader);
    turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(turned > 0, "the stick pushed right turned [%.4f]", turned);
    zox_tst_ib_look(world, look, (int2) { 0, 10 }, float2_zero, reader);
    const float4 pitched = quaternion_rotate(float4_inverse(level), zox_getv(eyes, LocalRotation3D));
    zox_tst_check(fabsf(2 * atan2f(pitched.x, pitched.w)) > 0.01f, "the pointer 10 pixels up and down didn't pitch its eyes");
    zox_setv(eyes, LocalRotation3D, level);
    const char* names[] = { "in third person", "held still", "not playing" };
    for (byte i = 0; i < 3; i++) {
        zox_setv(camera, CameraState, i == 0 ? zox_camera_state_third_person : zox_camera_state_first_person);
        zox_set_tag(character, DisableMovement, i == 1);
        zox_setv(player, PlayerState, i == 2 ? zox_player_state_paused : zox_player_state_playing);
        zox_tst_ib_look(world, look, (int2) { 10, 10 }, (float2) { 0.5f, 0.5f }, reader);
        turned = zox_tst_ib_turned(world, character, before);
        zox_tst_check(!turned && quaternion_rotate(float4_inverse(level), zox_getv(eyes, LocalRotation3D)).x == 0,
            "%s, its look turned it [%.4f]", names[i], turned);
    }
    player_physics_turn = physics_turn;
}

static void zox_tst_ib_check_pause(ecs* world) {
    entity character, camera;
    const entity player = zox_tst_ib_player(world, &character, &camera);
    const entity pause = zox_tst_ib_action(world, player, zox_id(ActionPause));
    const entity reader = zox_id(player_pause_system);
    const entity game = zox_new();
    zox_set_link(world, player, GameLink, game);
    zox_setv(game, GameState, zox_game_state_playing);
    zox_setv(game, GameStateTarget, zox_game_state_playing);
    zox_tst_ib_hold(world, pause, 1);
    zox_run(world, reader);
    zox_tst_check(zox_getv(game, GameStateTarget) == zox_game_state_paused, "a press didn't pause the game");
    zox_setv(game, GameState, zox_game_state_paused);
    zox_tst_ib_hold(world, pause, 1);
    zox_run(world, reader);
    zox_tst_check(zox_getv(game, GameStateTarget) == zox_game_state_playing, "a press didn't play on");
    // changing state, it waits
    zox_setv(game, GameState, zox_game_state_playing);
    zox_setv(player, PlayerStateDirty, 1);
    zox_tst_ib_hold(world, pause, 1);
    zox_run(world, reader);
    zox_tst_check(zox_getv(game, GameStateTarget) == zox_game_state_playing, "a press paused the game as its player changed state");
    zox_setv(player, PlayerStateDirty, 0);
    // talking, it leaves the dialogue and the game plays on
    const entity process = zox_new();
    zox_setv(process, NodeExit, 0);
    zox_link(world, character, DialogueProcess, process);
    zox_set_link(world, character, PlayerLink, player);
    zox_setv(player, PlayerState, zox_player_state_dialogue_begin);
    zox_tst_ib_hold(world, pause, 1);
    zox_run(world, reader);
    zox_tst_check(!zox_getv(process, NodeExit) && zox_getv(game, GameStateTarget) == zox_game_state_playing,
        "a press as the dialogue began left it or paused the game");
    zox_setv(player, PlayerState, zox_player_state_dialogue_active);
    zox_tst_ib_hold(world, pause, 1);
    zox_run(world, reader);
    zox_tst_check(zox_getv(process, NodeExit), "a press didn't leave the dialogue");
    zox_tst_check(zox_getv(game, GameStateTarget) == zox_game_state_playing, "a press leaving the dialogue paused the game");
}

static void zox_tst_ib_check_move2(ecs* world) {
    entity character, camera;
    const entity player = zox_tst_ib_player(world, &character, &camera);
    const entity move = zox_tst_ib_action(world, player, zox_id(ActionMove)), run = zox_tst_ib_action(world, player, zox_id(ActionRun));
    const entity reader = zox_id(controller2_move_system);
    const entity body = zox_new();
    zox_tst_step(1.0 / 60);
    zox_add(body, Character2D);
    zox_setv(body, Velocity2D, float2_zero);
    zox_setv(body, Acceleration2D, float2_zero);
    zox_setv(body, Rotation2, 0);       // facing right
    zox_setv(body, Torque2D, 0);
    zox_setv(body, Alpha2D, 0);
    zox_setv(body, FlipX, 0);
    zox_set_link(world, player, CharacterLink, body);
    zox_setv(move, ZeviceStick, ((float2) { -0.5f, 0 }));     // right, the stick's x points left
    zox_run(world, reader);
    const float2 walked = zox_getv(body, Acceleration2D);
    zox_tst_check(walked.x > 0 && !walked.y, "the stick right pushed a 2D character [%.2f %.2f]", walked.x, walked.y);
    zox_tst_check(!zox_getv(body, Alpha2D), "the stick right turned a 2D character already facing right [%.2f]", zox_getv(body, Alpha2D));
    zox_setv(body, Acceleration2D, float2_zero);
    zox_tst_ib_hold(world, run, 1);
    zox_run(world, reader);
    zox_tst_check(zox_getv(body, Acceleration2D).x > walked.x * 1.1f, "running pushed a 2D character [%.2f], walking [%.2f]",
        zox_getv(body, Acceleration2D).x, walked.x);
    zox_tst_ib_hold(world, run, 0);
    zox_setv(move, ZeviceStick, ((float2) { 0, 0.5f }));
    zox_setv(body, Acceleration2D, float2_zero);
    zox_run(world, reader);
    zox_tst_check(zox_getv(body, Acceleration2D).y > 0, "the stick up pushed a 2D character [%.2f] up", zox_getv(body, Acceleration2D).y);
    zox_setv(body, Gravity2D, ((float2) { 0, -1 }));
    zox_setv(body, Grounded, ground_state_air);
    zox_setv(move, ZeviceStick, ((float2) { 0.5f, 0 }));
    zox_run(world, reader);
    zox_tst_check(zox_getv(body, FlipX), "the stick left didn't flip a platformer's character");
    zox_setv(move, ZeviceStick, ((float2) { -0.5f, 0 }));
    zox_run(world, reader);
    zox_tst_check(!zox_getv(body, FlipX), "the stick right didn't flip it back");
}

static void zox_tst_ib_check_free_camera(ecs* world) {
    entity character, camera;
    const entity player = zox_tst_ib_player(world, &character, &camera);
    const entity keyboard = spawn_keyboard(world, prefab_keyboard), mouse = spawn_mouse(world);
    zox_set_parent(world, keyboard, player);
    zox_set_parent(world, mouse, player);
    zox_remove(keyboard, Disabled);
    zox_remove(mouse, Disabled);
    const entity pointer = zox_get_child_by_id(world, mouse, zox_id(ZevicePointer));
    zox_setv(camera, Rotation3D, quaternion_identity);
    zox_setv(camera, LocalRotation3D, quaternion_identity);
    zox_setv(camera, LocalPosition3D, float3_zero);
    zox_setv(camera, Position3D, float3_zero);
    zox_setv(camera, Euler, float3_zero);
    zox_tst_step(1.0 / 60);
    // F1 frees the camera from its character, again puts it back
    const entity toggle = zox_tst_ib_action(world, player, zox_id(ActionFreeCamera));
    zox_tst_ib_hold(world, toggle, 1);
    zox_run(world, zox_id(free_roam_toggle_system));
    zox_tst_check(zox_getv(camera, CameraState) == zox_camera_state_free && zox_has(camera, CanRoam), "F1 didn't free the camera");
    zox_tst_ib_hold(world, toggle, 1);
    zox_run(world, zox_id(free_roam_toggle_system));
    zox_tst_check(zox_getv(camera, CameraState) == zox_camera_state_first_person && !zox_has(camera, CanRoam),
        "F1 again didn't put the camera back");
    // the right button roams a free camera and locks the mouse, again lets go
    zox_add(camera, CanRoam);
    zox_setm(pointer, ZevicePointerRight, process_input_button(0, 1));
    zox_run(world, zox_id(free_camera_toggle_system));
    zox_tst_check(zox_has(camera, Roaming) && zox_getv(mouse, MouseLock), "the right button didn't roam the camera");
    zox_setm(pointer, ZevicePointerRight, 0);
    // the keys fly it, along where it looks
    zox_setv(camera, Rotation3D, quaternion_identity);
    const byte keys[] = { zox_key_w, zox_key_s, zox_key_a, zox_key_d, zox_key_e, zox_key_q };
    const float3 ways[] = { { 0, 0, -1 }, { 0, 0, 1 }, { -1, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } };
    for (int i = 0; i < 6; i++) {
        zox_setv(camera, Position3D, float3_zero);
        const entity key = keyboard_get_key(world, keyboard, keys[i]);
        keyboard_set_key(world, key, 1);
        zox_run(world, zox_id(free_camera_move_system));
        keyboard_set_key(world, key, 0);
        const float3 flown = zox_getv(camera, Position3D);
        zox_tst_check(float3_length(flown) > 0 && float3_dot(float3_normalize(flown), ways[i]) > 0.999f,
            "free camera key [%i] flew it [%.4f %.4f %.4f]", i, flown.x, flown.y, flown.z);
    }
    // the mouse turns it, not a jump of pixels
    const entity look = zox_tst_ib_action(world, player, zox_id(ActionLook));
    zox_setv(camera, Euler, float3_zero);
    zox_setv(look, ZevicePointerDelta, ((int2) { 10, 0 }));
    zox_run(world, zox_id(free_camera_rotate_system));
    const float turned = zox_getv(camera, Euler).y;
    zox_tst_check(turned < 0, "the pointer right turned the free camera [%.4f]", turned);
    zox_setv(look, ZevicePointerDelta, ((int2) { 130, 0 }));
    zox_run(world, zox_id(free_camera_rotate_system));
    zox_tst_check(zox_getv(camera, Euler).y == turned, "a pointer's jump of 130 pixels turned the free camera");
    zox_remove(camera, Roaming);
    zox_setv(look, ZevicePointerDelta, ((int2) { 10, 0 }));
    zox_run(world, zox_id(free_camera_rotate_system));
    zox_tst_check(zox_getv(camera, Euler).y == turned, "the pointer turned a camera that isn't roaming");
    const entity w = keyboard_get_key(world, keyboard, zox_key_w);
    zox_setv(camera, Position3D, float3_zero);
    keyboard_set_key(world, w, 1);
    zox_run(world, zox_id(free_camera_move_system));
    keyboard_set_key(world, w, 0);
    zox_tst_check(float3_length(zox_getv(camera, Position3D)) == 0, "a key flew a camera that isn't roaming");
}

static byte zox_tst_input_bindings_ready(ecs* world) {
    return zox_alive(prefab_input_actions) && zox_alive(prefab_keyboard);
}

static void zox_tst_input_bindings_check(ecs* world) {
    zox_tst_ib_check_fly(world);
    zox_tst_ib_check_look(world);
    zox_tst_ib_check_pause(world);
    zox_tst_ib_check_move2(world);
    zox_tst_ib_check_free_camera(world);
}

static void zox_tsts_input_bindings(ecs* world) {
    (void) world;
    zox_tst_add("input_bindings", zox_tst_input_bindings_ready, zox_tst_input_bindings_check, 10);
    zox_tst_set_setup("input_bindings", NULL, 1);
}
