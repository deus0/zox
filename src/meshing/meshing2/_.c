// Chunk2's tiles as textured meshes: chunk > a ChunkMaterial for each of its terrain's materials > its meshes (doc/modules/meshing.md)

#include "com/_.c"
#include "fun/build.c"
#include "fun/liquid.c"
#include "pre/_.c"
#include "ins/_.c"
#include "eve/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_meshing2(ecs* world) {
    zox_module(meshing2);
    zox_components_meshing2(world);
    zox_prefabs_meshing2(world);
    zox_events_meshing2(world);
    zox_systems_meshing2(world);
#ifdef zox_tests
    zox_tsts_meshing2();
#endif
}
