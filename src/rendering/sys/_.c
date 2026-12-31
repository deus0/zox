#include "initialize.c"
#include "instance_lod.c"
#include "settings.c"
#include "mesh_fade.c"
#include "viewport_clear.c"

void zox_systems_rendering(ecs *world) {
    zox_system_1(
        initialize_mesh_system,
        zoxp_gpu_upload,
        [out] rendering.MeshGPULink,
        [none] core.Initialize,
    );
    zox_system_1(
        initialize_mesh_uvs_system,
        zoxp_gpu_upload,
        [out] rendering.UvsGPULink,
        [none] core.Initialize,
    );
    zox_system_1(
        initialize_mesh_colors_system,
        zoxp_gpu_upload,
        [out] rendering.ColorsGPULink,
        [none] core.Initialize,
    );
    zox_system_1(
        initialize_mesh_texture_system,
        zoxp_gpu_upload,
        [out] rendering.TextureGPULink,
        [none] core.Initialize,
    );
    zox_system(
        mesh_fade_system,
        zoxp_update,
        [out] rendering.MeshFade,
        [in] ?rendering.MeshRenderCount,
        [none] rendering.MeshFading
    );
    zox_system_1(
        viewport_clear_system,
        zoxp_begin,
        0
    );
}
