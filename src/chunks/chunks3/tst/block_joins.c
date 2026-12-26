// tst: block_joins, what a clinging block (vines) holds and joins, by what's round it (fun/block_joins.c)
//  - the 12 edges of a cube each a bit of its own, the same from either side
//  - on a floor: joined to one beside it on the same floor, up a wall there, over the floor's end to one round the
//    corner; not to one beside it over nothing
//  - its side and joins read back from its block data
//  - run: bash bsh/tst.sh block_joins
static uint zox_tst_joins_of(byte beside, byte past) {
    byte around[27] = { 0 };
    around[13] = 2;
    around[10] = 1;                 // the floor
    around[22] = beside;            // along +x
    around[19] = past;              // under that
    return block_joins(around);
}

void zox_tst_block_joins_check(ecs* world) {
    (void) world;
    uint edges = 0;
    int uneven = 0;
    for (byte side = 0; side < block_sides_count; side++) {
        for (byte other = 0; other < block_sides_count; other++) {
            if (side / 2 != other / 2) {
                edges |= 1u << block_edge(side, other);
                uneven += block_edge(side, other) != block_edge(other, side);
            }
        }
    }
    zox_tst_check(edges == 0x3ffc0 && !uneven, "the edges are bits [%x], [%i] not the same from both sides", edges, uneven);
    const uint floor = 1u << 2, over = 1u << block_edge(2, 1);
    zox_tst_check(zox_tst_joins_of(0, 0) == floor, "alone on a floor it joins [%x]", zox_tst_joins_of(0, 0));
    zox_tst_check(zox_tst_joins_of(2, 1) == (floor | over), "beside one on its floor it joins [%x]", zox_tst_joins_of(2, 1));
    zox_tst_check(zox_tst_joins_of(1, 1) == (floor | 1u << 1 | over), "at a wall's foot it joins [%x]", zox_tst_joins_of(1, 1));
    zox_tst_check(zox_tst_joins_of(0, 2) == (floor | over), "at the floor's end, one round it, it joins [%x]", zox_tst_joins_of(0, 2));
    zox_tst_check(zox_tst_joins_of(2, 0) == floor, "beside one over nothing it joins [%x]", zox_tst_joins_of(2, 0));
    BlockDatas datas = { 0 };
    const byte3 at = { 3, 0, 7 };
    set_block_joins(&datas, at, floor | over);
    uint joins, none;
    const byte side = get_block_joins(&datas, at, &joins);
    get_block_joins(&datas, (byte3) { 4, 0, 7 }, &none);
    zox_tst_check(side == 2 && joins == (floor | over), "read back it lies on [%i] and joins [%x]", side, joins);
    zox_tst_check(!none, "a place without any joins [%x]", none);
    dispose_BlockDatas(&datas);
}
