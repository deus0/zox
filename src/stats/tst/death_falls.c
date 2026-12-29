// tst: death_falls, a body with a skeleton falls as it dies and keeps its size, one without shrinks away (sys/death_animation.c)
//  - run: bash bsh/tst.sh death_falls
static byte zox_tst_death_falls_ready(ecs* world) {
    entity dead[2];
    for (byte i = 0; i < 2; i++) {
        dead[i] = zox_new();
        zox_setv(dead[i], AnimationState, zox_animation_none);
        zox_setv(dead[i], AnimationStart, 0);
        zox_add(dead[i], DeathDirty);
    }
    zox_add(dead[0], SkeletonOwner);
    zox_run(world, zox_id(death_animation_system));
    zox_tst_check(zox_getv(dead[0], AnimationState) == zox_animation_none, "a body with a skeleton shrinks as it dies");
    zox_tst_check(zox_getv(dead[1], AnimationState) == zox_animation_shrink, "one without a skeleton doesn't shrink");
    zox_delete(dead[0]);
    zox_delete(dead[1]);
    return 1;
}
