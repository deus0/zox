#include "light.c"

void zox_systems_wares(ecs* world) {
    zox_system(
        ware_light_system,
        zoxp_update,
        [in] rendering.Brightness(up ChildOf),
        [in] rendering.BlockBrightness(up ChildOf),
        [out] rendering.Brightness,
        [out] rendering.BlockBrightness,
        [none] wares.WareMesh(self|up ChildOf)
    );
}
