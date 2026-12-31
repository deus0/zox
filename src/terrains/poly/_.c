/*
 * +------------------------------------------------------+
 * | Zox Module: Poly Terrains                            |
 * |                                                      |
 * |  Heightmaps - Low Poly - Islands                     |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - a grid of heights (PolyHeights), the surface its triangles draw (collider_height_at)
 *      - doc/plans/poly_terrains.md
 *
 * */

#include "set/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "collisions/_.c"
#include "dbg/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_poly_terrains(ecs* world) {
    zox_module(poly_terrains);
    zox_components_poly_terrains(world);
    zox_systems_poly_collisions(world);
    spawn_prefabs_poly_terrains(world);
    zox_events_poly_terrains(world);
    static const char* launch_args[] = { "--poly-map", "--poly-seed", "--poly-out" };
    spawn_launch_args(world, zox_lookup(world, "poly_terrains"), launch_args, 3);
#ifdef zox_tests
    zox_tsts_poly_terrains();
#endif
}
