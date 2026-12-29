// tst: bone_pose, a near body's bone turns to what's asked of it and stops there (muscles/fun/muscle.c)
//  - a limb alone, quick and slow ones, asked for a turn at once, the most a punch asks (wound up to landed)
//  - at 30, 60 and 240 frames a second: it gets there, never past it (its muscles only slowed it as fast as they sped
//    it up: a punch's chest went to twice its twist and rang back)
//  - pushed off its pose it still turns off it, and comes back; a weight on it holds it off a little and no more
//  - after a pose that goes on at a steady speed it's on it, neither behind nor ahead (it ran a frame ahead)
//  - run: bash bsh/tst.sh bone_pose
#define zox_tst_bp_turn 0.65f

typedef struct { float at, spin; joint_drive drive; } zox_tst_bp_bone;

// turned about one axis for some seconds towards a turn going at a speed, returns the most it reached
static float zox_tst_bp_run(zox_tst_bp_bone* b, float turn, float speed, float quick, float pulled, float dt, float seconds) {
    float most = -1000;
    for (int i = 0; i < (int) (seconds / dt + 0.5f); i++) {
        const float wanted = turn + speed * dt * (i + 1);
        const float3 goes = muscle_goes(&b->drive, quaternion_from_axis_angle(float3_up, wanted), dt);
        b->spin = muscle_spin((float3) { 0, b->spin, 0 }, (float3) { 0, wanted - b->at, 0 }, goes, (float3) { 0, pulled, 0 }, quick, muscle_fastest, dt).y;
        b->at += b->spin * dt;
        most = fmaxf(most, b->at);
    }
    return most;
}

byte zox_tst_bone_pose_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_bone_pose_check(ecs* world) {
    (void) world;
    const float steps[] = { 1 / 30.0f, 1 / 60.0f, 1 / 240.0f }, quicks[] = { 60, 150, 1200 };
    for (byte k = 0; k < 9; k++) {
        const float dt = steps[k % 3], quick = quicks[k / 3], fps = 1 / dt;
        zox_tst_bp_bone b = { 0 };
        const float most = zox_tst_bp_run(&b, zox_tst_bp_turn, 0, quick, 0, dt, 0.6f);
        zox_log("[tst] bone_pose: at [%.0f] fps, quick [%.0f], to [%.2f]: the most [%.3f], ends [%.3f]", fps, quick, zox_tst_bp_turn, most, b.at);
        zox_tst_check(fabsf(b.at - zox_tst_bp_turn) < 0.01f, "at [%.0f] fps, quick [%.0f] it didn't reach its pose [%.3f]", fps, quick, b.at);
        zox_tst_check(most < zox_tst_bp_turn + 0.01f, "at [%.0f] fps, quick [%.0f] it turned past its pose [%.3f]", fps, quick, most);
        b.at += 0.3f;
        zox_tst_bp_run(&b, zox_tst_bp_turn, 0, quick, 0, dt, 0.6f);
        zox_tst_check(fabsf(b.at - zox_tst_bp_turn) < 0.01f, "at [%.0f] fps, quick [%.0f] pushed, it didn't come back [%.3f]", fps, quick, b.at);
        zox_tst_bp_run(&b, zox_tst_bp_turn, 0, quick, -quick * 0.5f, dt, 0.6f);
        const float dips = zox_tst_bp_turn - b.at;
        zox_tst_check(dips > 0.01f && dips < 0.05f, "at [%.0f] fps, quick [%.0f] a weight holds it off by [%.3f]", fps, quick, dips);
        zox_tst_bp_run(&b, zox_tst_bp_turn, 1, quick, 0, dt, 1);
        const float behind = zox_tst_bp_turn + 1 - b.at;
        zox_tst_check(fabsf(behind) < 0.002f, "at [%.0f] fps, quick [%.0f] it's [%.4f] behind a pose that goes on", fps, quick, behind);
    }
}

void zox_tsts_bone_pose(ecs* world) {
    (void) world;
    zox_tst_add("bone_pose", zox_tst_bone_pose_ready, zox_tst_bone_pose_check, 10);
    zox_tst_set_setup("bone_pose", NULL, 1);
}
