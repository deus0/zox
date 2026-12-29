//! Brain-local graphs with individual neurons, compact clusters and tick-based feedback.
// Uses Core, Collections, Genetics and Maths.
#include "dat/graph.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_neurals(ecs* world) {
    zox_module(neurals);
    zox_components_neurals(world);
    zox_prefabs_neurals(world);
    zox_systems_neurals(world);
    zox_debug_neurals(world);
#ifdef zox_tests
    zox_tsts_neurals();
#endif
}
