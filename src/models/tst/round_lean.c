// tst: round_lean, a block graph's round box that leans (block_round_has) goes from one end of its box to the other, straight
//  - 4 wide, 18 high, its top 6 further than its bottom: each layer between its ends has its middle where the lean has it, and
//    it's as wide all the way, its corners cut. It fills its box from the bottom to the top
//  - a band 16 wide and 12 high, 4 further: its ends are square to its lean, so its top falls a voxel every three it goes out,
//    and it's as thick all over
//  - run: bash bsh/tst.sh round_lean
static void zox_tst_round_lean_check(ecs* world) {
    (void) world;
    const int3 lower = { 6, 0, 0 }, upper = { 10, 18, 10 };
    const block_round lean = { 0, 6 };
    int empty = 0, off = 0, corners = 0;
    for (int y = lower.y; y < upper.y; y++) {
        int count = 0, sum = 0;
        for (int x = lower.x; x < upper.x; x++) for (int z = lower.z; z < upper.z; z++) {
            if (block_round_has(lean, lower, upper, (int3) { x, y, z })) {
                count++;
                sum += z;
            }
        }
        empty += !count;
        corners += count >= 16;
        off += y > 1 && y < upper.y - 2 && fabsf(sum / (float) count + 0.5f - (2 + 6 * (y + 0.5f) / 18)) > 0.5f;
    }
    zox_tst_check(!empty, "[%i] of its layers are empty", empty);
    zox_tst_check(!off, "[%i] of its layers aren't where its lean has them", off);
    zox_tst_check(!corners, "[%i] of its layers are square", corners);
    const int3 band = { 16, 12, 20 };
    int level = 0, thin = 0;
    for (int z = 5; z < band.z - 5; z++) {     // where no side cuts it
        int top = -1, thick = 0;
        for (int y = 0; y < band.y; y++) {
            if (block_round_has((block_round) { 0, 4 }, int3_zero, band, (int3) { band.x / 2, y, z })) {
                top = y;
                thick++;
            }
        }
        // the middle of its top end is 4 over its own
        level += fabsf(top + 0.5f - (6 + 4 - (z + 0.5f - 10) / 3)) > 0.75f;
        thin += abs(thick - 8) > 1;
    }
    zox_tst_check(!level, "[%i] of a band's columns end where its top would be level", level);
    zox_tst_check(!thin, "[%i] of its columns aren't as thick as the rest", thin);
}
