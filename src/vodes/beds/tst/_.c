#include "pad.c"

void zox_tsts_beds(ecs* world) {
    zox_tst_add("bed_pad", zox_tst_bed_pad_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_setup("bed_pad", NULL, 1);
    zox_tst_set_app("bed_pad");
    zox_tst_set_manual("bed_pad");
}
