// tst: crouch, a crouched skeleton eases down, its knees bend (bones/sys/arm_control.c)
//  - one bare person (walk_body.c), standing on flat ground, its CrouchState set and let go as the toggle and the held key do
//  - crouching: CrouchBlend eases to 1, its head goes down and its knee bends further
//  - let go: it eases back, its head up where it was and its knee as it was
//  - run: bash bsh/tst.sh crouch
#define zox_tst_crouch_dt (1.0 / 60)
#define zox_tst_crouch_limit 600

static float zox_tst_cr_head(ecs* world, const zox_tst_loco_body* b) {
    return zox_getv(zox_get_link(world, b->skeleton, HeadBoneLink), Position3D).y - zox_getv(b->skeleton, Position3D).y;
}

static float zox_tst_cr_knee(ecs* world, const zox_tst_loco_body* b) {
    return quaternion_angle(zox_getv(b->legs[0].calf, LocalRotation3D)) * radians_to_degrees;
}

// frames run until its blend is where its state sends it
static int zox_tst_cr_ease(ecs* world, const zox_tst_loco_body* b, byte crouched) {
    int steps = 0;
    while (steps < zox_tst_crouch_limit && (crouched ? zox_getv(b->skeleton, CrouchBlend) < 0.99f : zox_getv(b->skeleton, CrouchBlend) > 0.01f)) {
        zox_tst_loco_run(world, zox_tst_crouch_dt);
        steps++;
    }
    return steps;
}

static byte zox_tst_crouch_ready(ecs* world) {
    const int kinds[] = { 0 };
    zox_tst_loco_begin(world, kinds, 1, zox_tst_crouch_dt);
    const zox_tst_loco_body* b = &zox_tst_loco[0];
    const float head_standing = zox_tst_cr_head(world, b), knee_standing = zox_tst_cr_knee(world, b);
    zox_tst_check(!zox_getv(b->skeleton, CrouchBlend), "standing, its crouch blend is [%.2f]", zox_getv(b->skeleton, CrouchBlend));
    zox_setv(b->skeleton, CrouchState, 1);
    const int down = zox_tst_cr_ease(world, b, 1);
    zox_tst_check(down < zox_tst_crouch_limit, "its crouch blend is [%.2f] after [%i] frames", zox_getv(b->skeleton, CrouchBlend), down);
    const float head_crouched = zox_tst_cr_head(world, b), knee_crouched = zox_tst_cr_knee(world, b);
    zox_tst_check(head_crouched < head_standing - 0.05f, "crouched, its head went from [%.3f] to [%.3f]", head_standing, head_crouched);
    zox_tst_check(knee_crouched > knee_standing + 30, "crouched, its knee bent from [%.1f] to [%.1f] degrees", knee_standing,
        knee_crouched);
    zox_setv(b->skeleton, CrouchState, 0);
    const int up = zox_tst_cr_ease(world, b, 0);
    zox_tst_check(up < zox_tst_crouch_limit, "standing up, its crouch blend is [%.2f] after [%i] frames", zox_getv(b->skeleton, CrouchBlend), up);
    zox_tst_check(fabsf(zox_tst_cr_head(world, b) - head_standing) < 0.01f, "stood up, its head is [%.3f], not [%.3f]",
        zox_tst_cr_head(world, b), head_standing);
    zox_tst_check(fabsf(zox_tst_cr_knee(world, b) - knee_standing) < 5, "stood up, its knee is [%.1f], not [%.1f] degrees",
        zox_tst_cr_knee(world, b), knee_standing);
    zox_tst_loco_end(world, kinds, 1);
    return 1;
}

static void zox_tsts_crouch(ecs* world) {
    (void) world;
    zox_tst_add("crouch", zox_tst_crouch_ready, NULL, 10);
    zox_tst_set_setup("crouch", NULL, 1);
}
