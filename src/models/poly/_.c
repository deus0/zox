/*
 * +------------------------------------------------------+
 * | Zox Module: Poly Models (models submodule)           |
 * |                                                      |
 * |  Low poly meshes from a seed: rocks, trees           |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  - no voxels: triangles, each its own colour, for the lit material (doc/modules/models.md)
 */
#include "fun/rock.c"
#include "fun/tree.c"
#include "ins/rock.c"
#include "ins/tree.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_poly_models(ecs* world) {
    zox_module(poly_models);
#ifdef zox_tests
    zox_tsts_poly_models();
#endif
}
