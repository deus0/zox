#include "light.c"
#include "look.c"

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
    zox_system(ware_turn_system, zoxp_update, [out] transforms3.LocalRotation3D, [none] wares.WareLookedAt);
    zox_system(ware_look_system, zoxp_update, [none] core.TriggerActionB, [none] !raycasts.RaycastHanded);
    zox_system(ware_take_system, zoxp_update, [in] core.TriggerActionB, [none] (wares.WareLook, *));
}
