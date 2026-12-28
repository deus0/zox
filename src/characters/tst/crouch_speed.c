// tst: crouch_speed, a crouching character walks slower, and doesn't run (characters3/fun/move.c)
//  - a bare character with a skeleton: its top speed crouched is the walk's times crouch_speed, standing again the walk's
//  - running, it is faster; crouched as it runs, it is still the crouched walk's
static byte zox_tst_crouch_speed_ready(ecs* world) {
    const entity character = zox_new(), skeleton = zox_new();
    zox_set_link(world, character, SkeletonLink, skeleton);
    zox_setv(skeleton, CrouchState, 0);
    const float walk = character3_top_speed(world, character).y;
    zox_setv(skeleton, CrouchState, 1);
    const float crouched = character3_top_speed(world, character).y;
    zox_tst_check(fabsf(crouched - walk * crouch_speed) < 0.001f, "crouched its top speed is [%.3f], not [%.2f] of [%.3f]", crouched,
        crouch_speed, walk);
    zox_add(character, Running);
    zox_tst_check(character3_top_speed(world, character).y == crouched, "crouched and running its top speed is [%.3f], not [%.3f]",
        character3_top_speed(world, character).y, crouched);
    zox_setv(skeleton, CrouchState, 0);
    zox_tst_check(character3_top_speed(world, character).y > walk, "running its top speed is [%.3f], not over [%.3f]",
        character3_top_speed(world, character).y, walk);
    zox_remove(character, Running);
    zox_tst_check(character3_top_speed(world, character).y == walk, "stood up its top speed is [%.3f], not [%.3f]",
        character3_top_speed(world, character).y, walk);
    return 1;
}
