
// todo: lines_ui should be seperate
// todo: add a purely lines2D that doesn't rely on UI transforms
#include "com/_.c"
#include "shd/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/render.c"
#endif

void import_lines2(ecs* world) {
    zox_module(lines2);
    zox_components_lines2(world);
    zox_events_lines2(world);
    zox_systems_line2(world);
    spawn_prefabs_lines2D(world);
    zox_shaders_lines2(world);
#ifdef zox_tests
#ifndef zox_module_universe
    zox_tsts_lines2_render();   // its ui line needs a canvas (ui, above geometry): the full app
#endif
#endif
}
