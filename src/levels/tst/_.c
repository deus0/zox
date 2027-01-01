#include "cut.c"
#include "crate.c"
#include "build.c"
#include "portal.c"
#include "door.c"
#include "sight.c"
#include "things.c"

void zox_tsts_levels(void) {
    zox_tst_add("level_cut", zox_tst_level_cut_ready, zox_tst_level_cut_check, 5);
    zox_tst_set_setup("level_cut", NULL, 1);
    zox_tst_add("level_crate", zox_tst_level_crate_ready, zox_tst_level_crate_check, 5);
    zox_tst_set_setup("level_crate", NULL, 1);
    zox_tst_add("level_build", zox_tst_level_build_ready, zox_tst_level_build_check, 10);
    zox_tst_set_setup("level_build", NULL, 1);
    zox_tst_add("level_portal", zox_tst_level_portal_ready, zox_tst_level_portal_check, 10);
    zox_tst_set_setup("level_portal", NULL, 1);
    zox_tst_add("level_door", zox_tst_level_door_ready, zox_tst_level_door_check, 10);
    zox_tst_set_setup("level_door", NULL, 1);
    zox_tst_add("level_sight", zox_tst_level_sight_ready, zox_tst_level_sight_check, 5);
    zox_tst_set_setup("level_sight", NULL, 1);
    zox_tst_add("level_told", zox_tst_level_told_ready, zox_tst_level_told_check, 10);
    zox_tst_set_setup("level_told", NULL, 1);
    zox_tst_add("level_maker", zox_tst_level_maker_ready, zox_tst_level_maker_check, 10);
    zox_tst_set_setup("level_maker", NULL, 1);
    zox_tst_add("level_field", zox_tst_level_field_ready, zox_tst_level_field_check, 10);
    zox_tst_set_setup("level_field", NULL, 1);
}
