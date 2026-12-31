// tst: level_cut, a hole cut out of a box (maths' obb_cut), as a doorway and a portal's way through a wall are
//  - a point in the box is in one of what's left, or in the hole, whichever way the box is turned; none is in both
//  - run: bash bsh/tst.sh level_cut
static byte zox_tst_level_cut_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_level_cut_check(ecs* world) {
    (void) world;
    const float4 turns[2] = { quaternion_identity, quaternion_from_axis_angle(float3_up, 0.6f) };
    for (int turn = 0; turn < 2; turn++) {
        const obb wall = obb_new((float3) { 1, 2, 3 }, turns[turn], (float3) { 4, 2, 0.25f });
        const obb hole = obb_new((float3) { 1, 1, 3 }, turns[turn], (float3) { 0.5f, 1, 1 });
        obb left[6];
        const int count = obb_cut(&wall, &hole, left);
        int wrong = 0;
        for (int i = 0; i < 1000; i++) {
            const float3 local = { (i % 10 - 4.45f) * 0.85f, (i / 10 % 10 - 4.45f) * 0.42f, (i / 100 - 4.45f) * 0.05f };
            const float3 point = float3_add(wall.centre, float4_rotate_float3(turns[turn], local));
            int in = obb_contains(&hole, point);
            for (int j = 0; j < count; j++) {
                in += obb_contains(&left[j], point);
            }
            wrong += in != 1;
        }
        zox_tst_check(count == 3, "a doorway at a wall's foot left [%i] pieces, expected 3", count);
        zox_tst_check(!wrong, "[%i] of 1000 points are in none or two of them, turn %i", wrong, turn);
    }
}
