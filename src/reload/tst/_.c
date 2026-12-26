#include "probe/_.c"
#include "library.c"

void zox_tsts_reload(ecs* world) {
    zox_tst_add("library_swap", zox_tst_library_swap_ready, zox_tst_library_swap_check, 60);
    zox_tst_add("library_refused", zox_tst_library_refused_ready, zox_tst_library_refused_check, 60);
}
