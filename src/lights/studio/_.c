/*
 * Module: Studio Lights (lights submodule)
 *
 *      - Models and bodies lit as in a studio: what their light needs worked out of their voxels, kept on the gpu while Studio Light's on
 *        (doc/modules/rendering.md, drawn by rendering3's vox_studio.c)
 *
 * */
#include "dat/_.c"
#include "fun/_.c"
#include "com/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_studio_lights(ecs* world) {
    zox_module(studio_lights);
    zox_components_studio_lights(world);
    zox_systems_studio_lights(world);
    zox_events_studio_lights(world);
#ifdef zox_tests
    zox_tsts_studio_lights();
#endif
}
