/*
 * +------------------------------------------------------------------+
 * | Zox Module: Genetics                                             |
 * |                                                                  |
 * |  Traits - Inheritance - Breeding - Mutations - Variation         |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
// Uses Core and Maths. How it works: doc/modules/genetics.md
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "eve/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_genetics(ecs* world) {
    zox_module(genetics);
    zox_components_genetics(world);
    zox_events_genetics(world);
#ifdef zox_tests
    zox_tsts_genetics();
#endif
}
