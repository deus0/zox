// tst: move_steer, how a character steered to its speed gets there (characters3/sys/move.c, move_quick), stepped here
//  - to its speed, turned straight back and let go: the same at 60, 30 and 15 frames a second
//  - never over its speed, still in the end; in the air, nothing asked, it goes on
static float3 zox_tst_move_steer_step(float3 velocity, float3 wanted, float fps, byte grounded) {
    const float dt = 1 / fps;
    const physics_step step = physics_step_new(grounded ? 6 : 1, dt);
    const float3 push = character3_steer_push(step, dt, velocity, wanted, 1, grounded);
    return float3_add(float3_scale(velocity, step.keep), float3_scale(push, step.g));
}

static void zox_tst_move_steer_check(ecs* world) {
    (void) world;
    const float quick = move_quick, brake = move_brake;
    move_quick = 26;
    move_brake = 40;
    const float rates[] = { 60, 30, 15 };
    for (int i = 0; i < 3; i++) {
        const float fps = rates[i];
        float3 v = float3_zero;
        float most = 0;
        for (int f = 0; f < fps * 0.4f; f++) {
            v = zox_tst_move_steer_step(v, (float3) { 3, 0, 0 }, fps, 1);
            most = fmaxf(most, float3_length(v));
        }
        zox_tst_check(v.x > 2.7f && most < 3.001f, "at [%.0f] fps it's at [%.2f] of 3, at most [%.2f]", fps, v.x, most);
        for (int f = 0; f < fps * 0.4f; f++) {
            v = zox_tst_move_steer_step(v, (float3) { -3, 0, 0 }, fps, 1);
        }
        zox_tst_check(v.x < -2.7f && fabsf(v.z) < 0.001f, "at [%.0f] fps, turned back, it goes [%.2f %.2f]", fps, v.x, v.z);
        for (int f = 0; f < fps * 0.6f; f++) {
            v = zox_tst_move_steer_step(v, float3_zero, fps, 1);
        }
        zox_tst_check(float3_length(v) < 0.05f, "at [%.0f] fps, let go, it still goes [%.3f]", fps, float3_length(v));
    }
    const float3 air = character3_steer_push(physics_step_new(1, 1 / 60.0f), 1 / 60.0f, (float3) { 3, 0, 0 }, float3_zero, 1, 0);
    zox_tst_check(!float3_length(air), "in the air, nothing asked, it's pushed [%.2f]", float3_length(air));
    move_quick = quick;
    move_brake = brake;
}
