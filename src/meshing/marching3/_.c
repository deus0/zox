// Models' voxels drawn smooth on the cpu, by marching cubes: for those the gpu does not make (no compute, or finer than its grids, vox_gpu_depth_max)

byte zox_marching_models = 0;       // the Smooth Models setting, under GPU Meshing: models and bodies made while both are on (models_smooth)
#define marching_times 80           // how often its points settle between their neighbours: a step of up to about 5 voxels is gone
#define marching_back 0.04f         // the pull back to the voxels' own faces each time, what's bigger is a shape and stays

zox_tag(SettingMarchingModels);

#include "fun/on.c"
#include "fun/surface.c"
#include "fun/mesh.c"
#include "sys/build.c"
#include "eve/settings.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_marching3(ecs* world) {
    zox_module(marching3);
    zox_launch_help("Game", "        --smooth-models     the Smooth Models setting: models and bodies drawn without their steps\n");
    zoxd_tag(SettingMarchingModels);
    spawn_launch_arg(world, zox_lookup(world, "marching3"), "--smooth-models");
    zox_on_add(marching_launch_event, [none] args.ArgInvoke);
    zox_system(
        marching_mesh_build_system,
        zoxp_update,
        [in] rendering.RenderDepth,
        [out] rendering.MeshIndicies,
        [out] rendering.MeshVertices,
        [out] rendering.MeshColors,
        [none] rendering.SmoothMesh,
        [none] !rendering.GpuMesh,
        [none] rendering.BuildMesh
    );
    zox_on_add(marching_settings_event, [none] meshing3.SettingGpuMeshing);
    zox_on_add(marching_setting_event, [in] settings.SettingByte, [none] marching3.SettingMarchingModels, [none] core.Dirty);
#ifdef zox_tests
    zox_tsts_marching3(world);
#endif
}
