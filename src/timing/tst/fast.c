// tst: time_fast, the program run faster in longer steps (sys/fast.c)
//  - asked for steps of half a second, a second long: ten frames of a tenth, a clock of a realm's going as far, then it ended
//  - ended by an event a few frames in, it's over at once
//  - run: bash bsh/tst.sh time_fast --module timing
static entity zox_tst_fast;
static byte zox_tst_fast_stage;
static int zox_tst_fast_frames;
static double zox_tst_fast_began;

static byte zox_tst_time_fast_ready(ecs* world) {
    zox_tst_waiting = "a second to pass in long steps";
    if (zox_tst_fast_stage == 0) {
        zox_tst_fast = zox_tst_clock_new(world, 1, 0);
        time_fast_begin(world, zox_tst_fast, 0.5f, 1);
        zox_tst_fast_began = zox_current_time;
        zox_tst_fast_stage = 1;
        return 0;
    }
    if (zox_tst_fast_stage == 1) {
        if (!zox_tst_fast_frames++) {
            return 0;       // the frame it was asked for in was a usual one
        }
        if (zox_has(zox_tst_fast, FastStep)) {
            zox_tst_check(fabs(zox_delta_time - 0.1) < 1e-6, "a long frame passed [%.4f]s, not a tenth", zox_delta_time);
            zox_tst_check(fabs(zox_getv(zox_tst_fast, ClockDelta) - 0.1) < 1e-6, "a clock passed [%.4f]s in it",
                zox_getv(zox_tst_fast, ClockDelta));
            return 0;
        }
        const double passed = zox_current_time - zox_tst_fast_began;
        zox_tst_check(passed > 0.95 && passed < 1.15, "a second of it took [%i] frames and passed [%.2f]s", zox_tst_fast_frames, passed);
        zox_tst_check(zox_time_step == 0, "its time up, a frame's still [%.2f]s", zox_time_step);
        time_fast_begin(world, zox_tst_fast, 0.05f, 1000);
        zox_tst_fast_stage = 2;
        return 0;
    }
    zox_tst_waiting = "frames of 0.05s";
    if (fabs(zox_delta_time - 0.05) >= 1e-6) {
        return 0;
    }
    time_fast_end(world, zox_tst_fast);
    return 1;
}

static void zox_tst_time_fast_check(ecs* world) {
    zox_tst_check(!zox_has(zox_tst_fast, FastStep) && zox_time_step == 0, "ended by an event, a frame's still [%.2f]s", zox_time_step);
    zox_delete(zox_tst_fast);
}
