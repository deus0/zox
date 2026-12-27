// tst: orbit_drag, a look by pixels at the orbit camera, from its devices through a player's actions (no world spawn)
//  - a player with a mouse and a touchscreen of the test's, moved a case at a time, its actions filled, then read
//  - finger drag {50,0}: yaw turns by -50 * orbit_mouse; {0,50}: pitch by 50 * orbit_mouse; one begun on a ui by nothing
//  - mouse: same x, its y the other way; playing or not (a free camera's turned in any state)
//  - the wheel zooms by its notches, not looking; first person it leaves the distance alone, it stays in its limits
//  - a Disabled device gives nothing
//  - orbit_follow_yaw: standing still returns the yaw given; running along -z with amount 1 returns 0
//  - run: bash bsh/tst.sh orbit_drag
static entity zox_tst_od_player;
static entity zox_tst_od_pointer;       // the mouse's
static entity zox_tst_od_finger;

static byte zox_tst_orbit_drag_ready(ecs* world) {
    return zox_alive(prefab_input_actions);
}

// what its pointer moved turns the camera: x yaw, y pitch, its device's mode on
static float2 zox_tst_od_look(ecs* world, entity pointer, int2 delta) {
    const entity player = zox_tst_od_player;
    zox_setv(player, DeviceMode, pointer == zox_tst_od_finger ? zox_device_mode_touchscreen : zox_device_mode_keyboardmouse);
    zox_setv(pointer, ZevicePointerDelta, delta);
    fill_input_actions(world, zox_get_child_by_id(world, player, zox_id(InputActions)));
    zox_setv(pointer, ZevicePointerDelta, int2_zero);
    const entity look = get_input_action(world, player, zox_id(ActionLook));
    return orbit_look(world, player, zox_getv(look, ZevicePointerDelta), zox_getv(look, ZeviceStick));
}

static void zox_tst_od_turned(ecs* world, const char* name, entity pointer, int2 delta, float yaw, float pitch) {
    const float2 in = zox_tst_od_look(world, pointer, delta);
    zox_tst_check(fabsf(in.x - yaw * orbit_mouse) < 1e-4f && fabsf(in.y - pitch * orbit_mouse) < 1e-4f,
        "%s: yaw [%.4f] pitch [%.4f], expected [%.4f %.4f]", name, in.x, in.y, yaw * orbit_mouse, pitch * orbit_mouse);
}

// the camera's distance after the wheel's turned
static float zox_tst_od_zoom(ecs* world, entity camera, int notches) {
    zox_setv(zox_tst_od_pointer, ZeviceWheel, ((int2) { 0, notches }));
    fill_input_actions(world, zox_get_child_by_id(world, zox_tst_od_player, zox_id(InputActions)));
    zox_setv(zox_tst_od_pointer, ZeviceWheel, int2_zero);
    zox_run(world, zox_id(orbit_zoom_system));
    return zox_getv(camera, OrbitDistance);
}

static void zox_tst_orbit_drag_check(ecs* world) {
    const entity player = zox_tst_od_player = zox_new();
    const entity mouse = spawn_mouse(world), touch = zox_new(), camera = zox_new();
    zox_add(touch, Device);
    zox_add(touch, Touchscreen);
    zox_set_parent(world, mouse, player);
    zox_set_parent(world, touch, player);
    zox_remove(mouse, Disabled);
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_set_link(world, player, CameraLink, camera);
    zox_setv(camera, OrbitDistance, 6);
    spawn_input_actions(world, player);
    set_input_map(world, player, zox_id(MapOrbitCamera), 1);    // a plain entity's camera doesn't put it on
    zox_setv(mouse, MouseLock, 1);
    zox_setv(camera, CameraState, zox_camera_state_third_person);
    zox_tst_od_pointer = zox_get_child_by_id(world, mouse, zox_id(ZevicePointer));
    // held, on the right side: it swipes (touch_look_swiping)
    const entity finger = zox_tst_od_finger = spawn_zevice_pointer(world, prefab_zevice_pointer, touch, zox_device_stick_right, 0);
    zox_add(finger, Finger);
    zox_setv(finger, ZevicePointer, process_input_button(0, 1));
    zox_tst_od_turned(world, "the mouse right, not playing", zox_tst_od_pointer, (int2) { 50, 0 }, -50, 0);
    set_input_map(world, player, zox_id(MapGameplay), 1);
    zox_tst_od_turned(world, "the mouse right", zox_tst_od_pointer, (int2) { 50, 0 }, -50, 0);
    zox_tst_od_turned(world, "the mouse up", zox_tst_od_pointer, (int2) { 0, 50 }, 0, -50);
    zox_tst_od_turned(world, "a finger right", finger, (int2) { 50, 0 }, -50, 0);
    zox_tst_od_turned(world, "a finger up", finger, (int2) { 0, 50 }, 0, 50);
    zox_add(finger, TouchLookBlocked);
    zox_tst_od_turned(world, "a finger begun on a ui", finger, (int2) { 50, 0 }, 0, 0);
    const float closer = zox_tst_od_zoom(world, camera, 2);
    zox_tst_check(fabsf(closer - (6 - 2 * orbit_wheel)) < 1e-4f, "two notches zoomed from [6] to [%.2f]", closer);
    zox_tst_check(zox_tst_od_zoom(world, camera, -100) == orbit_distance_max, "zoomed far out, past its limit");
    zox_setv(camera, CameraState, zox_camera_state_first_person);
    zox_tst_check(zox_tst_od_zoom(world, camera, 2) == orbit_distance_max, "first person, the wheel zoomed");
    zox_add(mouse, Disabled);
    zox_tst_od_turned(world, "a Disabled mouse", zox_tst_od_pointer, (int2) { 50, 0 }, 0, 0);
    zox_delete(player);
    zox_delete(camera);
    // orbit_follow_yaw: standing still keeps the yaw
    zox_tst_check(orbit_follow_yaw(0.7f, ((float3) { 0, 0, 0 }), 1) == 0.7f,
        "follow yaw standing gave [%.4f], not 0.7", orbit_follow_yaw(0.7f, ((float3) { 0, 0, 0 }), 1));
    // orbit_follow_yaw: running along -z turns the yaw to 0
    const float yaws = orbit_follow_yaw(0.7f, ((float3) { 0, 0, -1 }), 1);
    zox_tst_check(fabsf(yaws) < 1e-4f, "follow yaw running -z gave [%.4f], not 0", yaws);
}
