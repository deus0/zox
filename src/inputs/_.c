/*
 * +------------------------------------------------------+
 * | Zox Module: Inputs                                   |
 * |                                                      |
 * |  Keyboard - Mouse - Touch - Gamepad - State          |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - defines base types for device handling
 *      - emulates state changes of physical devices
 *
 *  TODO:
 *
 *      - If Device Disabled Detect Start/Connect inputs in another system
 *      - Use that state to connect a new device to a player
 *
 * */
const float bumper_button_cutoff = 0.5f;
const float joystick_min_cutoff = 0.08f;
// a stick's dead zone, round (of its length, 0 to 1): an old xbox controller's sticks rest a fifth off the middle (they
//  drifted with 0.08 an axis), past it scaled from 0 so it doesn't jump (stick_deadzone)
float gamepad_stick_deadzone = 0.2f;
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_inputs(ecs* world) {
    zox_module(inputs);
    zox_components_inputs(world);
    zox_systems_input(world);
    spawn_prefabs_inputs(world);
    spawn_input_defaults(world);
    spawn_launch_arg(world, zox_lookup(world, "inputs"), "--tst");
    zox_events_inputs(world);
#ifdef zox_tests
    zox_tsts_inputs(world);
#endif
}
