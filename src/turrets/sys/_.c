#include "sight.c"
#include "glance.c"
#include "aim.c"
#include "turn.c"
#include "fire.c"
#include "soul.c"
#include "look.c"

void zox_systems_turrets(ecs* world) {
    zox_system(
        turret_sight_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] core.RadiusFloat,
        [out] core.Target,
        [out] ai.TargetPosition,
        [none] turrets.Turret
    );
    zox_system(
        turret_search_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] core.RadiusFloat,
        [out] core.Target,
        [out] ai.TargetPosition,
        [none] turrets.Turret,
        [none] turrets.TurretSearching
    );
    zox_system(
        turret_glance_system,
        zoxp_post_update,
        [in] core.Target,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [out] ai.TargetPosition,
        [none] turrets.Turret
    );
    // main thread, terms up a tree (doc/engine/systems.md): with the frame's other main thread ones, in the middle of the threaded each
    //  is two waits for every worker (tst pipeline_syncs)
    zox_system_1(
        turret_aim_system,
        zoxp_spawn,
        [in] ai.TargetPosition(up ChildOf),
        [in] transforms3.Rotation3D(up ChildOf),
        [in] transforms3.Position3D,
        [in] transforms3.LocalRotation3D,
        [in] physics3.JointAxis,
        [in] turrets.TurretMotor,
        [in] timing.ClockDelta,
        [in] physics3.Omega3D,
        [out] physics3.Alpha3D,
        [none] ?turrets.TurretHead,
        [none] turrets.TurretPart
    );
    zox_system(
        turret_turn_system,
        zoxp_physics,
        [in] physics3.JointAxis,
        [in] physics3.JointLimits,
        [in] timing.ClockDelta,
        [out] physics3.Alpha3D,
        [out] physics3.Omega3D,
        [out] transforms3.LocalRotation3D,
        [none] turrets.TurretPart
    );
    zox_system_1(
        turret_look_system,
        zoxp_spawn,
        [in] rendering.Brightness(up ChildOf),
        [in] rendering.BlockBrightness(up ChildOf),
        [in] rendering.MeshFade(up ChildOf),
        [in] rendering.RenderDepth(up ChildOf),
        [out] rendering.Brightness,
        [out] rendering.BlockBrightness,
        [out] rendering.MeshFade,
        [in] rendering.RenderDepth,
        [none] turrets.TurretHead
    );
    zox_system_1(
        turret_fire_system,
        zoxp_spawn,
        [in] core.Target(up ChildOf),
        [in] ai.TargetPosition(up ChildOf),
        [in] timers.Activate,
        [in] timers.WarmupState,
        [in] timers.WarmupAt,
        [in] timers.CooldownState,
        [in] timers.CooldownAt,
        [out] timers.ActivateBegin,
        [none] skills.Skill,
        [none] turrets.Turret(up ChildOf)
    );
    zox_system_1(
        turret_recoil_system,
        zoxp_spawn,
        [in] timers.Activate,
        [none] skills.Shoot,
        [none] turrets.Turret(up ChildOf)
    );
    zox_system_1(
        turret_soul_system,
        zoxp_spawn,
        [in] stats.StatValue,
        [in] stats.ExperienceValue,
        [none] stats.StatSoul,
        [none] slots.DataDirty,
        [none] turrets.Turret(up ChildOf)
    );
}
