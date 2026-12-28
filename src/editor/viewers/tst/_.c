#include "scene.c"

static void zox_tsts_viewers(void) {
    zox_tst_add("scene_view", zox_tst_scene_view_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_args("scene_view", "--window 640x360");
    zox_tst_set_setup("scene_view", zox_tst_ui_screen_setup_or(NULL), 1);
    zox_tst_ui_set_app("scene_view");
    zox_tst_set_manual("scene_view");
}
