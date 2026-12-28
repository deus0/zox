#include "lid.c"
#include "loot.c"
#include "facing.c"
#include "taken.c"
#include "blocks.c"

void zox_tsts_chests(ecs* world) {
    zox_tst_add("chest_lid", zox_tst_chest_lid_ready, zox_tst_chest_lid_check, 30);
    zox_tst_add("chest_facing", zox_tst_chest_facing_ready, zox_tst_chest_facing_check, 30);
    zox_tst_add("chest_loot", zox_tst_chest_loot_ready, zox_tst_chest_loot_check, 30);
    zox_tst_add("chest_taken", zox_tst_chest_taken_ready, zox_tst_chest_taken_check, 30);
    zox_tst_set_manual("chest_taken");
    zox_tst_add("chest_blocks", zox_tst_chest_blocks_ready, zox_tst_chest_blocks_check, 10);
    zox_tst_set_setup("chest_blocks", NULL, 1);
    zox_tst_set_manual("chest_blocks");
}
