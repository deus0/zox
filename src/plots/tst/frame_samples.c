// tst: frame_samples, each frame's time goes onto the frame samples once, the newest last (frame_samples_system)
//  - frames of 10, 20, 30.. ms: the last four samples go up by 10
//  - run: bash bsh/tst.sh frame_samples
static int zox_tst_fsm_frames;

static byte zox_tst_fsm_ready(ecs* world) {
    (void) world;
    zox_tst_step(++zox_tst_fsm_frames * 0.01);
    return zox_tst_fsm_frames == 8;
}

static void zox_tst_fsm_check(ecs* world) {
    const DoubleData* data = zox_get(frame_times_samples, DoubleData);
    const double* last = &data->value[data->length - 4];
    zox_tst_check(last[0] > 9, "the samples have no frames [%.1f]", last[0]);
    for (byte i = 1; i < 4; i++) {
        zox_tst_check(fabs(last[i] - last[i - 1] - 10) < 0.01, "a sample of [%.1f]ms comes after one of [%.1f], not 10 more", last[i], last[i - 1]);
    }
}

static void zox_tsts_frame_samples() {
    zox_tst_add("frame_samples", zox_tst_fsm_ready, zox_tst_fsm_check, 10);
}
