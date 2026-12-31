/*
 * +--------------------------------------------------------------+
 * | Zox Module: Geometry                                         |
 * |                                                              |
 * |  Cubes - Spheres - Planes - Cylinders - Lines                |
 * |                                                              |
 * |  Uses: Rendering - Transforms                                |
 * |                                                              |
 * +--------------------------------------------------------------+
 */
#include "com/_.c"
#include "dat/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "lines/_.c"
#include "capsules/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_geometry(ecs* world) {
    zox_module(geometry);
    zox_components_geometry(world);
    zox_prefabs_geometry(world);
    zox_add_module(lines);
    zox_add_module(capsules);
#ifdef zox_tests
    zox_tsts_geometry();
#endif
}
