#include "light_volume.c"

static void zox_systems_studio_lights(ecs* world) {
    zox_system(
        light_volume_make_system,
        zoxp_update,
        [out] studio_lights.LightVolumeJob,
        [none] !studio_lights.LightVolumeMade,
        [none] !chunks3.ChunkUpdate
    );
    zox_system_1(
        light_volume_upload_system,
        zoxp_spawn,
        [in] studio_lights.LightVolumeJob,
        [none] studio_lights.LightVolumeMade
    );
    zox_system_1(
        light_volume_stale_system,
        zoxp_spawn,
        [none] rendering3.LightVolumeGPULink,
        [none] chunks3.ChunkUpdate
    );
}
