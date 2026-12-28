// tst: chest_blocks, a chest's block roll gives the item of one of its realm's blocks (fun/open.c chest_loot_kind_item)
//  - a bare realm of three blocks with an item each: thirty picks, each block's item comes and nothing else
//  - it gave none till 2026-12-29: the item is a link, and a link asked for by zox_has is always 0
//  - run: bash bsh/tst.sh chest_blocks
#define zox_tst_chest_blocks_count 3
static entity zox_tst_chest_blocks_realm, zox_tst_chest_blocks_items[zox_tst_chest_blocks_count];

static byte zox_tst_chest_blocks_ready(ecs* world) {
    BlockLinks blocks = { 0 };
    for (byte i = 0; i < zox_tst_chest_blocks_count; i++) {
        const entity block = zox_new();
        zox_tst_chest_blocks_items[i] = zox_new();
        zox_link(world, block, ItemLink, zox_tst_chest_blocks_items[i]);
        add_to_BlockLinks(&blocks, block);
    }
    zox_tst_chest_blocks_realm = zox_new();
    zox_set_ptr(zox_tst_chest_blocks_realm, BlockLinks, blocks);
    return 1;
}

static void zox_tst_chest_blocks_check(ecs* world) {
    int given[zox_tst_chest_blocks_count] = { 0 };
    for (uint pick = 0; pick < 30; pick++) {
        const entity item = chest_loot_kind_item(world, zox_tst_chest_blocks_realm, chest_loot_block, pick);
        for (byte i = 0; i < zox_tst_chest_blocks_count; i++) {
            given[i] += item == zox_tst_chest_blocks_items[i];
        }
    }
    for (byte i = 0; i < zox_tst_chest_blocks_count; i++) {
        zox_tst_check(given[i] == 10, "block [%i]'s item came [%i] times of 30", i, given[i]);
    }
}
