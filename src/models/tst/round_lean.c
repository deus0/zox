// tst: round_lean, a block graph's round box that leans (block_round_has) goes from one end of its box to the other, straight
//  - 4 wide, 18 high, its top 6 further than its bottom: each layer has voxels, its middle where the lean has it, its bottom's at
//    the one end and its top's at the other. As wide all the way, its corners cut
//  - run: bash bsh/tst.sh round_lean
static void zox_tst_round_lean_check(ecs* world) {
    (void) world;
    const int3 lower = { 6, 0, 0 }, upper = { 10, 18, 10 };
    int empty = 0, off = 0, corners = 0, ends = 0;
    for (int y = lower.y; y < upper.y; y++) {
        int count = 0, sum = 0;
        for (int x = lower.x; x < upper.x; x++) for (int z = lower.z; z < upper.z; z++) {
            if (block_round_has((block_round) { 0, 6 }, lower, upper, (int3) { x, y, z })) {
                count++;
                sum += z;
                ends |= (!y && !z) | (y == upper.y - 1 && z == upper.z - 1) << 1;
            }
        }
        empty += !count;
        corners += count >= 16;
        off += count && fabsf(sum / (float) count + 0.5f - (2 + 6 * (y + 0.5f) / 18)) > 0.5f;
    }
    zox_tst_check(!empty, "[%i] of its layers are empty", empty);
    zox_tst_check(!off, "[%i] of its layers aren't where its lean has them", off);
    zox_tst_check(!corners, "[%i] of its layers are square", corners);
    zox_tst_check(ends == 3, "it doesn't reach both ends of its box [%i]", ends);
}
