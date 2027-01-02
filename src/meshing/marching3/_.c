// Models' voxels drawn smooth on the cpu, by marching cubes: for those the gpu does not make (no compute, or finer than its grids, vox_gpu_depth_max)

#include "set/_.c"
#define marching_times 80           // how often its points settle between their neighbours: a step of up to about 5 voxels is gone
#define marching_back 0.04f         // the pull back to the voxels' own faces each time, what's bigger is a shape and stays

#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_marching3(ecs* world) {
    zox_module(marching3);
    zox_launch_help("Game", "        --smooth-models     the Smooth Models setting: models and bodies drawn without their steps\n");
    zox_components_marching3(world);
    spawn_launch_arg(world, zox_lookup(world, "marching3"), "--smooth-models");
    zox_systems_marching3(world);
    zox_events_marching3(world);
#ifdef zox_tests
    zox_tsts_marching3(world);
#endif
}
