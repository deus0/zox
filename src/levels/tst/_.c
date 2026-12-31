#include "cut.c"
#include "crate.c"

void zox_tsts_levels(void) {
    zox_tst_add("level_cut", zox_tst_level_cut_ready, zox_tst_level_cut_check, 5);
    zox_tst_set_setup("level_cut", NULL, 1);
    zox_tst_add("level_crate", zox_tst_level_crate_ready, zox_tst_level_crate_check, 5);
    zox_tst_set_setup("level_crate", NULL, 1);
}
