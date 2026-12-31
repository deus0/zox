// tst: flesh_shoulders, a skeleton's shoulders_back takes its shoulder joints so far back and its arms with them, nothing else
//  - run: bash bsh/tst.sh flesh_shoulders
#define zox_tst_shoulders_back 0.2f     // heads, of 10 voxels each

static ModelLimbs zox_tst_shoulders_grow(float back) {
    ModelLimbs limbs = { 0 };
    const SkeletonLook look = { .heads = 7, .legs = 0.5f, .knee = 0.5f, .ankle = 0.3f, .neck = 0.3f, .shoulders = 1, .slope = 0.1f, .shoulders_back = back,
        .hips = 0.7f, .arms = 0.3f, .elbow = 0.5f, .hand = 0.6f, .foot = 0.8f, .arch = 0.1f, .arms_out = 20, .stance = 0.4f };
    skeleton_grow(&(SkeletonDraw) { .limbs = &limbs, .head = 10 }, &look);
    return limbs;
}

static void zox_tst_shoulders_check(ecs* world) {
    ModelLimbs plain = zox_tst_shoulders_grow(0), back = zox_tst_shoulders_grow(zox_tst_shoulders_back);
    int arms = 0;
    for (int i = 0; i < plain.length && plain.length == back.length; i++) {
        const byte part = plain.value[i].part, arm = part == body_shoulder || part == body_upper_arm || part == body_forearm || part == body_hand;
        const float3 off = float3_sub(back.value[i].to, plain.value[i].to);
        const float expected = arm ? -zox_tst_shoulders_back * 10 : 0;
        arms += arm;
        zox_tst_check(fabsf(off.x) < 0.001f && fabsf(off.y) < 0.001f && fabsf(off.z - expected) < 0.001f, "part [%i] went [%f %f %f], not [%f] back", part, off.x, off.y, off.z, -expected);
    }
    zox_tst_check(arms == 8 && plain.length == back.length, "[%i] parts of two arms, not 8", arms);
    dispose_ModelLimbs(&plain);
    dispose_ModelLimbs(&back);
}
