// tst: hunched_walk, a hunched body (SpineStoop) leans at rest and walks as any does (sys/arm_control.c)
//  - the course's person (walk_body.c), stooped: standing its chest leans ahead by its stoop, its head kept level; walking
//    its feet still step, one then the other, and its chest leans no less
//  - run: bash bsh/tst.sh hunched_walk
#define zox_tst_hunched_stoop 0.5f
#define zox_tst_hunched_frames 180

// radians its chest leans ahead
static float zox_tst_hunched_lean(ecs* world, const zox_tst_loco_body* b) {
    const float3 up = float4_rotate_float3(zox_getv(b->chest, Rotation3D), float3_up);
    return atan2f(up.z, up.y);
}

static byte zox_tst_hunched_walk_ready(ecs* world) {
    const double dt = 1.0 / 60;
    const int kind = 0;
    zox_tst_loco_spawn(world, kind);
    const zox_tst_loco_body* b = &zox_tst_loco[kind];
    zox_set(b->skeleton, SpineStoop, { zox_tst_hunched_stoop });
    zox_tst_loco_run(world, dt);
    bone_bodies_add(world, b->skeleton);
    for (int f = 0; f < zox_tst_loco_settle; f++) {
        zox_tst_loco_run(world, dt);
    }
    const float stands = zox_tst_hunched_lean(world, b);
    const float3 head = float4_rotate_float3(zox_getv(zox_get_link(world, b->skeleton, HeadBoneLink), Rotation3D), float3_up);
    zox_tst_check(fabsf(stands - zox_tst_hunched_stoop) < 0.05f, "standing it leans [%.2f], not its stoop [%.2f]", stands,
        zox_tst_hunched_stoop);
    zox_tst_check(head.y > 0.95f, "its head's up is [%.2f], not level", head.y);
    zox_setv(b->owner, Velocity3D, ((float3) { 0, 0, 1.3f }));
    zox_setv(b->skeleton, WalkState, 1);
    float least = 9;
    int steps = 0, ahead = -1;
    for (int f = 0; f < zox_tst_hunched_frames; f++) {
        zox_tst_loco_run(world, dt);
        least = fminf(least, zox_tst_hunched_lean(world, b));
        const int now = zox_getv(b->legs[0].foot, Position3D).z > zox_getv(b->legs[1].foot, Position3D).z ? 0 : 1;
        steps += ahead >= 0 && now != ahead;
        ahead = now;
    }
    zox_tst_check(steps >= 4, "its feet passed each other [%i] times walking", steps);
    zox_tst_check(least > zox_tst_hunched_stoop * 0.7f, "walking it straightened to [%.2f]", least);
    zox_tst_loco_end(world, &kind, 1);
    return 1;
}

void zox_tsts_hunched_walk(ecs* world) {
    zox_tst_add("hunched_walk", zox_tst_hunched_walk_ready, NULL, 30);
    zox_tst_set_setup("hunched_walk", NULL, 1);
}
