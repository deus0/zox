#include "edit.c"
#include "features.c"
#include "nodegraph.c"
#include "slices.c"
#include "picture.c"
#include "variety_shape.c"
#include "variety_color.c"
#include "variety.c"
#include "light_volume.c"

void zox_debug_models(ecs* world) {
    zoxd(ModelSlices);
    zoxd(ModelPicture);
    zoxd(ModelVariety);
    // off till their launch arguments ask for a run, tools never on in a game (tst pipeline_syncs)
    zox_system_1(
        model_slices_system,
        zoxp_dbg_end,
        [out] models.ModelSlices
    );
    zox_disable(zox_id(model_slices_system));
    zox_system_1(
        model_picture_system,
        zoxp_dbg_end,
        [out] models.ModelPicture
    );
    zox_disable(zox_id(model_picture_system));
    zox_system_1(
        model_variety_system,
        zoxp_dbg_end,
        [out] models.ModelVariety
    );
    zox_disable(zox_id(model_variety_system));
    zoxd(LightVolumeJob);
    zox_define_hooks(LightVolumeJob);
    zoxd_tag(LightVolumeMade);
    zox_on_add(light_volume_asked_event, [none] rendering3.LightVolumeAsked);
    zox_system(
        light_volume_make_system,
        zoxp_update,
        [out] models.LightVolumeJob,
        [none] !models.LightVolumeMade,
        [none] !chunks3.ChunkUpdate
    );
    zox_system_1(
        light_volume_upload_system,
        zoxp_spawn,
        [in] models.LightVolumeJob,
        [none] models.LightVolumeMade
    );
    zox_system_1(
        light_volume_stale_system,
        zoxp_spawn,
        [none] rendering3.LightVolumeGPULink,
        [none] chunks3.ChunkUpdate
    );
    zox_on_add(studio_light_setting_event, [none] rendering3.SettingStudioLight, [none] core.Dirty);
}
