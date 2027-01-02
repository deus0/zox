
// NOTE: Keyboard navigation now broken

// TODO: We should handle navigator selection differently so it properly  removes/adds when device mode changes

#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/spatial.c"
#include "tst/close_nav.c"
#include "tst/slider_dpad.c"
#include "tst/slider_bare.c"
#include "tst/selection.c"
#endif

void import_navigation(ecs* world) {
    zox_module(navigation);
    zox_systems_navigation(world);
    zox_events_navigation(world);
#ifdef zox_tests
    zox_tsts_navigation();
#endif
}