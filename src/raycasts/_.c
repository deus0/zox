//zoxc_byte(RaycasterResult);
//zoxc_entity(Target);       //! A target entity for the Raycaster
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_raycasts(ecs* world) {
    zox_module(raycasts);
    zox_components_raycasts(world);
    //zoxd_byte(RaycasterResult);
    //zoxd_entity(Target);
    zox_systems_raycasts(world);
    prefab_set_game_prefabs(world);
#ifdef zox_tests
    zox_tsts_raycasts();
#endif
}
