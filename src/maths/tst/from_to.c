// tst: quaternion_from_to, the turn from one way to another is all of it, however small, pure logic
//  - ways a millionth to all but half round apart: turned by it the first is the second (under a degree it was no turn at
//    all, a planted foot was off by millimetres)
//  - run: bash bsh/tst.sh quaternion_from_to
static void zox_tst_from_to_check(ecs* world) {
    (void) world;
    const float turns[] = { 0, 0.0001f, 0.002f, 0.01f, 0.014f, 0.3f, 1.5f, 3 };
    for (int i = 0; i < 8; i++) {
        const float3 from = { 0, 0, 2 }, to = { sinf(turns[i]), 0, cosf(turns[i]) };
        const float3 got = float4_rotate_float3(quaternion_from_to(from, to), float3_normalize(from));
        zox_tst_check(float3_distance(got, to) < 0.00001f, "ways [%.4f] radians apart, turned it was off by [%.6f]", turns[i], float3_distance(got, to));
    }
}

static void zox_tsts_from_to(void) {
    zox_tst_add("quaternion_from_to", zox_tst_maths_ready, zox_tst_from_to_check, 10);
    zox_tst_set_manual("quaternion_from_to");
    zox_tst_set_setup("quaternion_from_to", NULL, 1);
}
