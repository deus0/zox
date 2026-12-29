#include "window.c"

static void zox_tsts_brains(void) {
    zox_tst_add("brain_window", brain_window_ready, brain_window_check, 40);
    zox_tst_set_manual("brain_window");
    zox_tst_set_setup("brain_window", zox_tst_ui_setup_or(NULL), 1);
    zox_tst_ui_set_app("brain_window");
}
