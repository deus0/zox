#include "kind.c"
#include "joints.c"
#include "place.c"
#include "sight.c"

void zox_tsts_turrets(ecs* world) {
    zoxd(TstTurret);
    zox_tst_add("turret_joints", zox_tst_turret_joints_ready, zox_tst_turret_joints_check, 10);
    zox_tst_add("turret_place", zox_tst_turret_place_ready, zox_tst_turret_place_check, 60);
    zox_tst_add("turret_sight", zox_tst_turret_sight_ready, zox_tst_turret_sight_check, 60);
    static const char* const tests[] = { "turret_joints", "turret_place", "turret_sight" };
    for (byte i = 0; i < 3; i++) {
        zox_tst_set_setup(tests[i], NULL, 1);
        zox_tst_set_manual(tests[i]);   // new ones are by hand first (doc/engine/tests.md)
    }
}
