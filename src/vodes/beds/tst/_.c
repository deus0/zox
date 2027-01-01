#include "pad.c"
#include "bed_home.c"
#include "bed_lie.c"

void zox_tsts_beds(ecs* world) {
    zox_tst_add("bed_pad", zox_tst_bed_pad_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_setup("bed_pad", NULL, 1);
    zox_tst_set_app("bed_pad");
    zox_tst_set_manual("bed_pad");
    zox_tst_add("bed_home", zox_tst_bhm_ready, zox_tst_bhm_check, 20);
    zox_tst_set_setup("bed_home", NULL, 1);
    zox_tst_set_app("bed_home");
    zox_tst_set_manual("bed_home");
    zox_tst_add("bed_lie", zox_tst_bed_lie_ready, NULL, 20);
    zox_tst_set_setup("bed_lie", NULL, 1);
    zox_tst_set_manual("bed_lie");
}