#include "camera_sky.c"
#include "orbit.c"
#include "colors.c"

void zox_systems_sky(ecs* world) {
    zoxd_system_dirty(SkyColors);
    zox_system_1(sky_colors_upload_system, zoxp_gpu_upload,
        [in] rendering.MaterialGPULink,
        [in] sky.MaterialSky,
        [in] colorz.ColorRGB,
        [in] colorz.SecondaryColorRGB,
        [none] sky.SkyColorsUpdate,
        [none] !rendering.MaterialRequest);

    zox_system(sun_orbit_system, zoxp_update,
        [in] timing.ClockTime(up ChildOf),
        [in] sky.DayLength,
        [in] sky.DayStart,
        [in] sky.OrbitRadius,
        [in] sky.OrbitTilt,
        [out] transforms3.Position3D,
        [none] sky.Sun);

    zox_system(
        camera_sky_system,
        zoxp_update,
        [out] cameras.SkyTint,
        [out] ?cameras.SunDirection,
        [out] ?cameras.SunColor
    );
}
