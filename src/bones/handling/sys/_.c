#include "handling.c"
#include "rise.c"
#include "hands.c"
#include "probe.c"

void zox_systems_handling(ecs* world) {
    // before the walk poses the body, after its balance: what its hands pull at, how it leans and bends for it
    zox_system(
        handling_system,
        zoxp_update,
        [in] rendering3.BoneLinks,
        [out] Handling,
        [out] bones.LandDip,
        [none] bones.Skeleton,
        [none] physics.SimulationNear
    );
    zox_filter(
        loose_ones,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] transforms3.Bounds3D,
        [none] loose3.Loose3D,
        [none] !colliders.NoClip
    );
    zox_system_ctx(
        loose_probe_system,
        zoxp_follow,
        loose_ones,
        [out] SurfaceProbe
    );
    // a fallen body up by its own limbs, before its hands are placed
    zox_system(
        body_rise_system,
        zoxp_follow,
        [in] rendering3.BoneLinks,
        [out] bones.Balance,
        [none] bones.Skeleton,
        [none] physics.SimulationNear
    );
    // after physics moved it all and the swings had the arms: the hands on what they touch, where it is now
    zox_system(
        handling_hands_system,
        zoxp_follow,
        [in] rendering3.BoneLinks,
        [out] Handling,
        [none] bones.Skeleton,
        [none] physics.SimulationNear
    );
}
