// a viewer's actions and what presses them: over gameplay's, under a text field's and the terminal's
static void spawn_actions_viewers(ecs* world) {
    add_input_action(world, zox_id(ActionViewHold), 1, 0);
    const entity look = add_input_action(world, zox_id(ActionViewLook), 0, 0);
    zox_setv(look, ZevicePointerDelta, int2_zero);
    const entity sticks[] = { zox_id(ActionViewFly), zox_id(ActionViewLift), zox_id(ActionViewDolly), zox_id(ActionViewSpeed) };
    for (uint i = 0; i < sizeof(sticks) / sizeof(*sticks); i++) {
        add_input_action(world, sticks[i], 0, 1);
    }
    const entity map = zox_id(MapViewer), held = zox_id(MapViewerHeld);
    zox_setv(map, InputMapPriority, 17);
    zox_setv(held, InputMapPriority, 18);
    bind_input(world, map, zox_id(ActionViewHold), zox_id(Mouse), zox_id(ZevicePointerRight), 0);
    const byte notches[] = { zox_wheel_up, zox_wheel_down };
    for (byte i = 0; i < 2; i++) {
        bind_input(world, map, zox_id(ActionViewDolly), zox_id(Mouse), zox_id(ZeviceWheel), notches[i]);
        bind_input(world, held, zox_id(ActionViewSpeed), zox_id(Mouse), zox_id(ZeviceWheel), notches[i]);
    }
    bind_input(world, held, zox_id(ActionViewLook), zox_id(Mouse), zox_id(ZevicePointerDelta), 0);
    bind_key_axis(world, held, zox_id(ActionViewFly), zox_key_w, (float2) { 0, 1 });
    bind_key_axis(world, held, zox_id(ActionViewFly), zox_key_s, (float2) { 0, -1 });
    bind_key_axis(world, held, zox_id(ActionViewFly), zox_key_a, (float2) { -1, 0 });
    bind_key_axis(world, held, zox_id(ActionViewFly), zox_key_d, (float2) { 1, 0 });
    bind_key_axis(world, held, zox_id(ActionViewLift), zox_key_e, (float2) { 0, 1 });
    bind_key_axis(world, held, zox_id(ActionViewLift), zox_key_q, (float2) { 0, -1 });
}
