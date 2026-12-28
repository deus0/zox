// tst: load_lids, the eyes of a player close as a load starts and open after it, by the clock (sys/load3.c)
//  - a bare player with a camera that has lids, the step 1/60 s: loading shuts them in the time they close in, and the 3D label
//    fades in once they're shut
//  - the load done: they stay shut a while, then open in the time they open in, and the load stops driving them
//  - run: bash bsh/tst.sh load_lids
static byte zox_tst_load_lids_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_load_lids_check(ecs* world) {
    const entity player = zox_new(), camera = zox_new();
    zox_setv(camera, CameraLids, 0);
    zox_link(world, player, CameraLink, camera);
    const entity old_player = zox_players[0];
    const byte old_playing = players_playing, old_dark = load_dark, old_hold = load_dark_hold, old_lids = load_lids;
    const float old_fade = huds3_label_fade;
    const double old_held = load_dark_held, old_dt = zox_delta_time;
    zox_players[0] = player;
    players_playing = 1;
    load_dark = 1;
    load_dark_hold = 0;
    load_lids = 0;
    load_dark_held = 0;
    huds3_label_fade = 0;
    zox_delta_time = 1.0 / 60.0;
    const int close_frames = (int) ceilf(load_dark_close * 60);
    for (int i = 0; i < close_frames / 2; i++) {
        zox_run(world, zox_id(load_lids_system));
    }
    const float half = zox_getv(camera, CameraLids);
    zox_tst_check(half > 0.3f && half < 0.7f, "half the closing time the lids are [%f]", half);
    for (int i = 0; i < close_frames; i++) {
        zox_run(world, zox_id(load_lids_system));
    }
    zox_tst_check(zox_getv(camera, CameraLids) == 1, "the lids are [%f] after the closing time, not shut", zox_getv(camera, CameraLids));
    zox_tst_check(huds3_label_fade > 0, "the label did not fade in over the shut lids");
    load_dark = 0;
    for (int i = 0; i < (int) ceilf((load_dark_hold_time + load_dark_open) * 60) + 4; i++) {
        zox_run(world, zox_id(load_lids_system));
    }
    zox_tst_check(zox_getv(camera, CameraLids) == 0, "the lids are [%f] after the load, not open", zox_getv(camera, CameraLids));
    zox_tst_check(!load_lids, "the load still drives the lids once they are open");
    zox_players[0] = old_player;
    players_playing = old_playing;
    load_dark = old_dark;
    load_dark_hold = old_hold;
    load_lids = old_lids;
    huds3_label_fade = old_fade;
    load_dark_held = old_held;
    zox_delta_time = old_dt;
    zox_delete(player);
    zox_delete(camera);
}

// tst: load_lids_frames, the same run by the pipeline: the lids shut in the frames the closing time asks for, so the system runs once a frame
//  - a system with no row of its own: run on every worker it would shut them in a fraction of the frames
static int zox_tst_lids_frames_now;
static entity zox_tst_lids_frames_player, zox_tst_lids_frames_camera;
static entity zox_tst_lids_frames_old_player;
static byte zox_tst_lids_frames_old_playing;

static byte zox_tst_load_lids_frames_ready(ecs* world) {
    if (!zox_tst_lids_frames_now) {
        zox_tst_step(1.0 / 60.0);
        zox_tst_lids_frames_player = zox_new();
        zox_tst_lids_frames_camera = zox_new();
        zox_setv(zox_tst_lids_frames_camera, CameraLids, 0);
        zox_link(world, zox_tst_lids_frames_player, CameraLink, zox_tst_lids_frames_camera);
        zox_tst_lids_frames_old_player = zox_players[0];
        zox_tst_lids_frames_old_playing = players_playing;
        zox_players[0] = zox_tst_lids_frames_player;
        players_playing = 1;
        load_dark = 1;
    }
    zox_tst_progress(zox_tst_lids_frames_now);
    zox_tst_lids_frames_now++;
    return zox_getv(zox_tst_lids_frames_camera, CameraLids) >= 1;
}

static void zox_tst_load_lids_frames_check(ecs* world) {
    const int wanted = (int) ceilf(load_dark_close * 60);
    zox_log("[tst] [metric] load_lids_frames: shut in [%i] frames, [%i] asked for", zox_tst_lids_frames_now, wanted);
    zox_tst_check(zox_tst_lids_frames_now >= wanted && zox_tst_lids_frames_now <= wanted + 4, "the lids shut in [%i] frames, not about [%i]",
        zox_tst_lids_frames_now, wanted);
    load_dark = 0;
    load_lids = 0;
    zox_players[0] = zox_tst_lids_frames_old_player;
    players_playing = zox_tst_lids_frames_old_playing;
    zox_delete(zox_tst_lids_frames_player);
    zox_delete(zox_tst_lids_frames_camera);
}
