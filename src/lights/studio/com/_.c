// (light_volume_ask and the box itself are rendering3's)
zox_tag(LightVolumeMade);       // its box is worked out, to be put on the gpu
#include "light_volume_job.c"

static void zox_components_studio_lights(ecs* world) {
    zoxd(LightVolumeJob);
    zox_define_hooks(LightVolumeJob);
    zoxd_tag(LightVolumeMade);
}
