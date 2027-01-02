#include "build.c"

static void zox_systems_marching3(ecs* world) {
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
}
