#include "swim.c"
#include "land.c"
#include "force.c"
#include "force2.c"
#include "weight.c"
#include "footsteps.c"

void zox_systems_jump(ecs* world) {
    // main thread, in the spawn phase with the other spawners: it spawns sounds (no workers, no extra merges)
    zox_system_1(
        footsteps_system,
        zoxp_spawn,
        [in] physics.Grounded,
        [in] physics3.Velocity3D,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [out] jumps.FootstepDistance,
        [none] jumps.Footsteps
    );
    zox_system(
        jump_land_system,
        zoxp_update,
        [in] physics.Grounded,
        [out] jumps.Jump
    );
    // in water, after the forces: it floats and drags (its forces land next frame)
    zox_system(
        swim_system,
        zoxp_physics,
        [in] physics3.Velocity3D,
        [in] physics3.Gravity3D,
        [out] physics3.Acceleration3D,
        [none] physics.InWater,
        [none] !physics.DisableMovement
    );
    zox_system(
        swim2_system,
        zoxp_physics,
        [in] physics2.Velocity2D,
        [in] physics2.Gravity2D,
        [out] physics2.Acceleration2D,
        [none] physics.InWater,
        [none] !physics.DisableMovement
    );
    // before the physics steps, so its push lands this frame: a push is worked out by a frame's length, given over the
    //  next's a hitch multiplied it, and the jump went too high (tst jump_uneven)
    zox_system(
        jump_force_system,
        zoxp_update,
        [out] physics3.Acceleration3D,
        [out] jumps.Jump,
        [in] ?physics3.Gravity3D,
        [none] !physics.DisableMovement
    );
    zox_system(
        jump_weight_system,
        zoxp_update,
        [in] physics.Grounded,
        [in] physics3.Velocity3D,
        [in] physics3.Gravity3D,
        [in] ?jumps.Jump,
        [out] physics3.Acceleration3D,
        [out] jumps.AirTime,
        [none] !physics.DisableMovement
    );
    zox_system(
        jump2_force_system,
        zoxp_update,
        [in] physics2.Gravity2D,
        [in] physics2.Velocity2D,
        [out] physics2.Acceleration2D,
        [out] jumps.Jump,
        [none] !physics.DisableMovement
    );
}
