// tst: leg_signs, which of a body's legs swing together (arm_swing.c's walk_leg_sign)
//  - two legs swing against each other, four as a trot: each against the one beside it and the one behind it
//  - wherever the body's middle is: a wide skirt put both of a person's legs on one side of it, they swung together
//  - run: bash bsh/tst.sh leg_signs
static void zox_tst_leg_signs_check(ecs* world) {
    (void) world;
    for (int off = -1; off <= 1; off++) {
        float3 places[4];
        for (byte i = 0; i < 4; i++) {
            places[i] = (float3) { off * 0.2f + (i & 1 ? 0.05f : -0.05f), 0, i < 2 ? 0.2f : -0.2f };
        }
        for (byte count = 2; count <= 4; count += 2) {
            for (byte i = 0; i < count; i++) {
                const float sign = walk_leg_sign(places, count, i);
                zox_tst_check(sign == -walk_leg_sign(places, count, i ^ 1), "leg [%i] of [%i] swings with the one beside it, off by [%i]", i, count, off);
                zox_tst_check(count == 2 || sign == -walk_leg_sign(places, count, i ^ 2), "leg [%i] of [%i] swings with the one behind it, off by [%i]", i, count, off);
            }
        }
    }
}
