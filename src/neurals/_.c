//! Brains of small neurons, each an entity, and clusters of many in one. They learn from rewards, steer themselves and grow.
// Uses Core, Timing, Genetics and Maths. How it works: doc/modules/neurals.md
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "dbg/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_neurals(ecs* world) {
    zox_module(neurals);
    zox_components_neurals(world);
    zox_prefabs_neurals(world);
    zox_events_neurals(world);
    zox_systems_neurals(world);
    zox_debug_neurals(world);
#ifdef zox_tests
    zox_tsts_neurals();
#endif
}
