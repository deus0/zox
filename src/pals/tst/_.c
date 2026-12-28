#include "chance.c"
#include "catch.c"
#include "rules.c"
#include "journal_frame.c"
#include "pose.c"
#include "slot_once.c"
#include "guard.c"

void zox_tsts_pals(ecs* world) {
    (void) world;
    zox_tst_add("capture_chance", zox_tst_capture_chance_ready, zox_tst_capture_chance_check, 10);
    zox_tst_add("zoxball_catch", zox_tst_zoxball_catch_ready, zox_tst_zoxball_catch_check, 10);
    zox_tst_add("pal_rules", zox_tst_pal_rules_ready, zox_tst_pal_rules_check, 10);
    zox_tst_add("pals_journal_frame", zox_tst_pals_journal_frame_ready, zox_tst_pals_journal_frame_check, 10);
    zox_tst_set_setup("pals_journal_frame", NULL, 1);
    zox_tst_add("zoxball_pose", zox_tst_zoxball_pose_ready, zox_tst_zoxball_pose_check, 10);
    zox_tst_set_setup("zoxball_pose", NULL, 1);
    zox_tst_set_manual("zoxball_pose");
    zox_tst_add("pal_slot_once", zox_tst_pal_slot_once_ready, zox_tst_pal_slot_once_check, 10);
    zox_tst_set_setup("pal_slot_once", NULL, 1);
    zox_tst_set_manual("pal_slot_once");
    zox_tst_add("pal_guard", zox_tst_pal_guard_ready, zox_tst_pal_guard_check, 10);
    zox_tst_set_setup("pal_guard", NULL, 1);
    zox_tst_set_manual("pal_guard");
}
