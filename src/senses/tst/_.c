#include "wall.c"
#include "who.c"
#include "who2.c"

void zox_tsts_senses(ecs* world) {
    (void) world;
    zox_tst_add("senses_who", zox_tst_maths_ready, zox_tst_senses_who_check, 10);
    zox_tst_set_setup("senses_who", NULL, 1);
    zox_tst_set_manual("senses_who");
    zox_tst_add("sensed_lost", zox_tst_maths_ready, zox_tst_sensed_lost_check, 10);
    zox_tst_set_setup("sensed_lost", NULL, 1);
    zox_tst_set_manual("sensed_lost");
    zox_tst_add("senses_who2", zox_tst_maths_ready, zox_tst_senses_who2_check, 10);
    zox_tst_set_setup("senses_who2", NULL, 1);
    zox_tst_set_manual("senses_who2");
}
