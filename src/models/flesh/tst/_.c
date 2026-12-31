#include "head.c"
#include "strokes.c"
#include "smooth.c"
#include "keep.c"
#include "crease.c"
#include "hang.c"
#include "shoulders.c"
#include "hair.c"
#include "part.c"

static void zox_tsts_flesh(void) {
    zox_tst_add("flesh_strokes", zox_tst_strokes_ready, zox_tst_strokes_check, 10);
    zox_tst_set_setup("flesh_strokes", NULL, 1);
    zox_tst_set_manual("flesh_strokes");
    zox_tst_add("flesh_smooth", zox_tst_smooth_ready, zox_tst_smooth_check, 10);
    zox_tst_set_setup("flesh_smooth", NULL, 1);
    zox_tst_set_manual("flesh_smooth");
    zox_tst_add("flesh_keep", zox_tst_keep_ready, zox_tst_keep_check, 10);
    zox_tst_set_setup("flesh_keep", NULL, 1);
    zox_tst_add("flesh_crease", zox_tst_crease_ready, zox_tst_crease_check, 10);
    zox_tst_set_setup("flesh_crease", NULL, 1);
    zox_tst_set_manual("flesh_crease");
    zox_tst_add("flesh_hang", zox_tst_hang_ready, zox_tst_hang_check, 10);
    zox_tst_set_setup("flesh_hang", NULL, 1);
    zox_tst_add("flesh_shoulders", zox_tst_hang_ready, zox_tst_shoulders_check, 10);
    zox_tst_set_setup("flesh_shoulders", NULL, 1);
    zox_tst_add("flesh_hair", zox_tst_hair_ready, zox_tst_hair_check, 10);
    zox_tst_set_setup("flesh_hair", NULL, 1);
    zox_tst_add("flesh_part", zox_tst_part_ready, zox_tst_part_check, 20);
    zox_tst_set_setup("flesh_part", NULL, 1);
}
