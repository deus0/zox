// tst: sdl_trigger, the analogue triggers work as buttons (gamepad_trigger_value in inputs/sys/controller.c)
//  - SDL reports them unipolar: 0 at rest, 32767 pulled (never negative)
//  - the value maps to 0..1 and a pulled trigger passes the bumper button cutoff
//  - run: bash bsh/tst.sh sdl_trigger
byte zox_tst_sdl_trigger_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_sdl_trigger_check(ecs* world) {
    (void) world;
    zox_tst_check(gamepad_trigger_value(0) == 0.0f, "a trigger at rest reads [%f]", gamepad_trigger_value(0));
    zox_tst_check(gamepad_trigger_value(32767) == 1.0f, "a pulled trigger reads [%f]", gamepad_trigger_value(32767));
    zox_tst_check(gamepad_trigger_value(20000) > bumper_button_cutoff,
        "a trigger at [%i] reads [%f], not over the button cutoff [%f]",
        20000, gamepad_trigger_value(20000), bumper_button_cutoff);
}
