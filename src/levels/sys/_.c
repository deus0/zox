#include "build.c"
#include "switch.c"
#include "button.c"
#include "field.c"
#include "turret.c"
#include "maker.c"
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
        [none] levels.LevelSwitch,
        [none] !levels.LevelButton
    );
    zox_system(
        level_button_system,
        zoxp_update,
        [in] levels.LevelRest,
        [in] transforms3.Rotation3D,
        [out] levels.LevelHeld,
        [out] transforms3.Position3D,
        [none] levels.LevelButton
    );
    zox_system(
        level_field_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] physics3.Velocity3D,
        [in] physics3.Gravity3D,
        [out] physics3.Acceleration3D,
        [none] levels.LevelRest
    );
    zox_system(
        level_turret_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] levels.LevelReach,
        [in] levels.LevelWide,
        [out] levels.LevelAims,
        [none] levels.LevelTurret
    );
    // main thread: it spawns what's made
    zox_system_1(
        level_maker_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] levels.LevelSeconds,
        [in] levels.LevelBurns,
        [out] levels.LevelHeld,
        [none] levels.LevelMaker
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
