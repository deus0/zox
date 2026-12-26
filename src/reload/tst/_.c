#include "probe/_.c"
#include "library.c"

void zox_tsts_reload(ecs* world) {
    zox_tst_add("library_swap", zox_tst_library_swap_ready, zox_tst_library_swap_check, 60);
    zox_tst_add("library_refused", zox_tst_library_refused_ready, zox_tst_library_refused_check, 60);
    zox_tst_add("library_registers", zox_tst_library_registers_ready, zox_tst_library_registers_check, 60);
    zox_tst_add("library_inlines", zox_tst_library_inlines_ready, zox_tst_library_inlines_check, 60);
    // as a test runs, so in the copies its new builds are read in too (fun/registers.c), never as the program starts
    if (zox_tst_testing) {
        zox_add_module(reload_probe);
    }
}
