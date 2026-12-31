// Turns chunks3's voxels into what's drawn: meshes on the cpu and gpu, their materials and lods, textures of voxes.

#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_meshing3(ecs* world) {
    zox_module(meshing3);
    // the children on each side of a node, which faces hide reads (get_node_sides_all_hide: colored meshes, borders):
    //  filled once here (the sides system filled it each run, before SidesOctree went)
    init_side_child_indices();
    zox_components_meshing3(world);
    zox_systems_meshing3(world);
    spawn_prefabs_meshing3(world);
    zox_events_meshing3(world);
#ifdef zox_tests
    zox_tsts_meshing3(world);
#endif
}
