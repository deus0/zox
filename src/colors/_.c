
// globals for now...
byte grayscale_mode = 0;
color viewport_clear_color = { 0, 0, 0, 255 };
#include "com/_.c"
#include "fun/_.c"
#include "dat/_.c"
#include "ins/pick.c"
#include "ins/color.c"
#include "ins/role.c"
#include "ins/dye.c"
#include "sys/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/oklch.c"
#include "tst/themes.c"
#include "tst/roles.c"
#include "tst/linear.c"
#include "tst/hues.c"
#include "tst/dyes.c"
#include "tst/hsv.c"
#include "tst/merge.c"
#endif

void spawn_prefabs_colors(ecs* world) {
    prefab_color_theme = spawn_prefab_color_theme(world);
    prefab_color = spawn_prefab_color(world);
    if (prefab_realm) {
        zox_add(prefab_realm, Colors);
    }
}

void import_colorz(ecs* world) {
    zox_module(colorz);
    zox_components_colors_com(world);
    zox_systems_colors(world);
    spawn_prefabs_colors(world);
    spawn_color_roles(world);
    spawn_themes_view(world);
#ifdef zox_tests
    zox_tsts_colors(world);
    zox_tsts_colors_merge(world);
#endif
}
