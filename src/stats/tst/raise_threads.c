// tst: levels_raise_threads, a raise and the regen of the same stat in one frame on the workers, none of the raises lost
//  - 2048 characters each with a health stat, half full of a big max, and a regen of it: the regen adds to the stat's value each frame
//  - each frame every character is asked for a raise again (LevelsRaise), so each is a try: 2048 a frame for 60 frames
//  - a control with the regen alone: a stat that was raised is the control's value more what the raise adds, each frame it was asked
//  - run: bash bsh/tst.sh levels_raise_threads
#define zox_tst_lrt_count 2048
#define zox_tst_lrt_frames 60
static entity zox_tst_lrt_users[zox_tst_lrt_count], zox_tst_lrt_stats[zox_tst_lrt_count], zox_tst_lrt_control;
static int zox_tst_lrt_now;

static entity zox_tst_lrt_user(ecs* world, entity* stat_out) {
    const entity user = zox_new(), stat = zox_new(), regen = zox_new();
    zox_add(user, Character);
    zox_set_parent(world, stat, user);
    zox_add(stat, Stat);
    zox_add(stat, StatHealth);
    zox_add(stat, StatState);
    zox_setv(stat, StatValue, 1);
    zox_setv(stat, StatValueMax, 1000000);
    zox_set_parent(world, regen, user);
    zox_add(regen, Stat);
    zox_add(regen, StatRegen);
    zox_setv(regen, StatValue, 10);
    zox_link(world, regen, StatLink, stat);
    *stat_out = stat;
    return user;
}

static byte zox_tst_levels_raise_threads_ready(ecs* world) {
    if (!zox_tst_lrt_now) {
        for (int i = 0; i < zox_tst_lrt_count; i++) {
            zox_tst_lrt_users[i] = zox_tst_lrt_user(world, &zox_tst_lrt_stats[i]);
        }
        entity control;
        zox_tst_lrt_user(world, &control);
        zox_tst_lrt_control = control;
    }
    // asked again once it has been answered
    for (int i = 0; i < zox_tst_lrt_count; i++) {
        if (!zox_has(zox_tst_lrt_users[i], LevelsRaise)) {
            zox_setv(zox_tst_lrt_users[i], LevelsRaise, 10);
        }
    }
    zox_tst_progress(zox_tst_lrt_now);
    return ++zox_tst_lrt_now > zox_tst_lrt_frames;
}

static void zox_tst_levels_raise_threads_check(ecs* world) {
    const float more = roundf(10 * stat_layout(0).body * health_level_increase);
    const float control = zox_getv(zox_tst_lrt_control, StatValue);
    int lost = 0, raised = 0;
    for (int i = 0; i < zox_tst_lrt_count; i++) {
        const int times = (int) roundf((zox_getv(zox_tst_lrt_stats[i], StatValueMax) - 1000000) / more);
        raised += times;
        lost += (int) roundf((control + (float) times * more - zox_getv(zox_tst_lrt_stats[i], StatValue)) / more);
    }
    zox_log("[tst] [metric] levels_raise_threads: [%i] raises, [%i] lost beside the regen", raised, lost);
    zox_tst_check(raised > 0, "nothing was raised");
    zox_tst_check(lost == 0, "[%i] raises were lost beside the regen", lost);
    for (int i = 0; i < zox_tst_lrt_count; i++) zox_delete(zox_tst_lrt_users[i]);
}
