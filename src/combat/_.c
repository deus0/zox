#include "com/_.c"
#include "set/_.c"
#include "sta/_.c"
#include "pre/_.c"
#include "sys/_.c"
#include "fun/_.c"
#include "dbg/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_combat(ecs* world) {
    zox_module(combat);
    zox_components_combat(world);
    zox_systems_combat(world);
    spawn_prefabs_combat(world);
    zox_events_combat(world);
#ifdef zox_tests
    zox_tsts_combat();
#endif
}
