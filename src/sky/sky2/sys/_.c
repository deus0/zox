#include "render.c"
#include "clouds.c"

static void zox_systems_sky2(ecs* world) {
    zox_render3_system(0, skybox2_render_system,
        [in] rendering.MaterialGPULink,
        [none] sky2.Skybox2,
        [none] !core.Invisible,
        [none] !sky.SkyColorsDirty);
    zox_system(cloud2_centre_system, zoxp_follow,
        [in] transforms2.Position2,
        [none] streaming.StreamerFar);
    zox_system(cloud2_drift_system, zoxp_update,
        [in] sky.CloudCentre(up ChildOf),
        [in] sky2.CloudField(up ChildOf),
        [out] transforms2.Position2,
        [none] sky.Cloud);
}
