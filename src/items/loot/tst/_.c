#include "roll.c"

void zox_tsts_loot(ecs* world) {
    (void) world;
    zox_tst_add("loot_roll", zox_tst_loot_roll_ready, zox_tst_loot_roll_check, 10);
    zox_tst_set_setup("loot_roll", NULL, 1);
    zox_tst_set_manual("loot_roll");
    zox_tst_add("loot_nested", zox_tst_loot_nested_ready, zox_tst_loot_nested_check, 10);
    zox_tst_set_setup("loot_nested", NULL, 1);
    zox_tst_set_manual("loot_nested");
}
