#include "sheet.c"

static void zox_tsts_studio_lights() {
    zox_tst_add("light_sheet", zox_tst_maths_ready, zox_tst_light_sheet_check, 10);
    zox_tst_set_setup("light_sheet", NULL, 1);
}
