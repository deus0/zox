#include "kind.c"
#include "joints.c"
#include "place.c"
#include "sight.c"
#include "shoots.c"
#include "keeps.c"
#include "perf.c"

void zox_tsts_turrets(ecs* world) {
    zoxd(TstTurret);
    zox_tst_add("turret_joints", zox_tst_turret_joints_ready, zox_tst_turret_joints_check, 10);
    zox_tst_add("turret_place", zox_tst_turret_place_ready, zox_tst_turret_place_check, 60);
    zox_tst_add("turret_sight", zox_tst_turret_sight_ready, zox_tst_turret_sight_check, 60);
    zox_tst_add("turret_shoots", zox_tst_turret_shoots_ready, zox_tst_turret_shoots_check, 60);
    zox_tst_add("turret_keeps", zox_tst_turret_keeps_ready, zox_tst_turret_keeps_check, 60);
    zox_tst_add("perf_turrets", zox_tst_perf_turrets_ready, zox_tst_perf_turrets_check, 180);
    zox_tst_set_setup("perf_turrets", NULL, 1);
    zox_tst_set_perf("perf_turrets");
    static const char* const tests[] = { "turret_joints", "turret_place", "turret_sight", "turret_shoots",
        "turret_keeps" };
    for (byte i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        zox_tst_set_setup(tests[i], NULL, 1);
        zox_tst_set_manual(tests[i]);   // new ones are by hand first (doc/engine/tests.md)
    }
    zox_tst_set_app("turret_shoots");
    zox_tst_set_setup("turret_shoots", zox_tst_renderer_setup_or(NULL), 1);
}
