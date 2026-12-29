#include "float.c"
#include "squeeze.c"

void zox_systems_floats(ecs* world) {
    zox_system(
        float_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] physics3.Velocity3D,
        [in] physics3.Gravity3D,
        [in] core.Seed,
        [in] floats.FloatHeight,
        [out] floats.FloatPulse,
        [out] handling.SurfaceProbe,
        [out] physics3.Acceleration3D,
        [none] !core.Dead,
        [none] !characters.Sleeping,
        [none] !physics.DisableMovement
    );
    zox_system(
        float_squeeze_system,
        zoxp_update,
        [in] floats.FloatPulse(up ChildOf),
        [out] transforms3.LocalScale3,
        [none] bones.BellBone
    );
}
