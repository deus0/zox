// tst: slider_bare, a gamepad's dpad right steps a selected slider (navigation_slider_system)
//  - the handle found by its SlideBounds alone, one without a LayoutPosition (as the prefab handle is):
//    the step leaves it alone instead of reading the component that is not there
//  - the same handle given its LayoutPosition steps as it did
//  - run: bash bsh/tst.sh slider_bare
static byte zox_tst_slider_bare_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_slider_bare_check(ecs* world) {
    const entity player = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_add(pad, Device);
    zox_set_parent(world, pad, player);
    prefab_add_navigator(world, pad);
    const entity dpad = zox_new();
    zox_setv(dpad, DeviceButtonType, zox_btn_dpad_right);
    zox_set_parent(world, dpad, pad);
    const entity slider = zox_new();
    zox_add(slider, SliderLabel);
    // the bare handle: SlideBounds and LayoutConstraints as the prefab's has, no LayoutPosition
    const entity handle = zox_new();
    zox_setv(handle, SlideBounds, ((float2) { 0, 1 }));
    zox_setv(handle, LayoutConstraints, ((int4) { 0, 100, 0, 0 }));
    zox_set_parent(world, handle, slider);
    zox_setv(pad, Target, handle);
    byte pressed = 0;
    devices_set_is_pressed(&pressed, 1);
    zox_setv(dpad, ZeviceButton, pressed);
    zox_setv(pad, SlideTimer, 0);
    zox_run(world, zox_id(navigation_slider_system));
    const byte has_position = zox_has(handle, LayoutPosition);
    zox_tst_check(!has_position, "the step gave the bare handle a LayoutPosition [%i]", has_position);
    // given its position, the same handle steps as any other
    zox_setv(handle, LayoutPosition, ((int2) { 50, 0 }));
    zox_setv(pad, SlideTimer, 0);
    zox_run(world, zox_id(navigation_slider_system));
    const int stepped = zox_getv(handle, LayoutPosition).x;
    zox_tst_check(stepped > 50, "the handle didn't step right [%i]", stepped);
    zox_delete(player);
    zox_delete(slider);
}
