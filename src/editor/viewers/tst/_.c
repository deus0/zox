// a viewer's window in its tab, done popping in
static byte zox_tst_viewer_open(ecs* world, entity window) {
    return zox_valid(window) && zox_has(window, DockTab) && zox_getv(window, LocalScale1) == 1;
}

#include "scene.c"
#include "texture.c"

static void zox_tst_add_viewer(const char* name, byte (*ready)(ecs* world)) {
    zox_tst_add(name, ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_args(name, "--window 640x360");
    zox_tst_set_setup(name, zox_tst_ui_screen_setup_or(NULL), 1);
    zox_tst_ui_set_app(name);
    zox_tst_set_manual(name);
}

static void zox_tsts_viewers(void) {
    zox_tst_add_viewer("scene_view", zox_tst_scene_view_ready);
    zox_tst_add_viewer("texture_view", zox_tst_texture_view_ready);
}
