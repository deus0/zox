#include "build.c"
#include "switch.c"
#include "move.c"
#include "fall.c"

void zox_systems_levels(ecs* world) {
    // main thread: it spawns
    zox_system_1(
        level_build_system,
        zoxp_spawn,
        [in] core.ZoxName,
        [none] levels.Level,
        [none] !levels.LevelBuilt
    );
    zox_system(
        level_switch_system,
        zoxp_update,
        [in] levels.LevelRest,
        [in] transforms3.Bounds3D,
        [out] transforms3.Position3D,
        [none] levels.LevelSwitch
    );
    // after the bodies' frame, met by them in the next
    zox_system(
        level_move_system,
        zoxp_follow,
        [in] levels.LevelRest,
        [in] levels.LevelRise,
        [in] levels.LevelSeconds,
        [in] transforms3.Bounds3D,
        [out] levels.LevelPhase,
        [out] transforms3.Position3D
    );
    zox_system(
        level_fall_system,
        zoxp_update,
        [in] levels.LevelRest,
        [out] transforms3.Position3D,
        [out] physics3.Velocity3D
    );
}
