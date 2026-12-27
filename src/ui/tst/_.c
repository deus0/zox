#include "transforms.c"
#ifdef zox_tests
#include "window_contents.c"
#include "scale_window.c"
#include "texture_size.c"

void zox_tsts_ui(ecs* world) {
    zox_tst_add("texture_size_fixed", zox_tst_maths_ready, zox_tst_texture_size_check, 5);
    zox_tst_set_setup("texture_size_fixed", NULL, 1);
    // a window's contents as it's resized: windows' layout, a render frame (render textures) in it
    zox_tst_add("window_contents_resize", zox_tst_window_contents_ready, zox_tst_window_contents_check, 20);
    zox_tst_set_setup("window_contents_resize", NULL, 1);
    zox_tst_ui_set_app("window_contents_resize");
    zox_tst_add("ui_scale_window", zox_tst_ui_scale_window_ready, zox_tst_ui_scale_window_check, 20);
    zox_tst_set_setup("ui_scale_window", NULL, 1);
    zox_tst_ui_set_app("ui_scale_window");
}
#endif
