// debugs need systems to be _1 main thread
byte is_debug_behaviour = 0;
byte is_debug_wander = 0;
byte is_debug_flee = 0;
byte is_debug_attack = 0;
#include "glance.c"   // before what turns as it looks around (npc_look_around)
#include "wander_system.c"
#include "flee_system.c"
#include "follow_system.c"
#include "route.c"
#include "path.c"
#include "round.c"
#include "steer.c"
#include "doors.c"
#include "behaviour_system.c"
#include "move.c"
#include "attack.c"
#include "attack_trigger.c"
#include "stay_upright_system.c"
#include "random_jumping.c"
#include "sight.c"

void zox_systems_npcs(ecs *world) {
    zox_system(
        npc_sight_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] transforms3.Bounds3D,
        [out] core.Target,
        [none] ai.Npc
    );
    zox_system(
        npc_glance_system,
        zoxp_update,
        [in] core.Target,
        [none] ai.Npc
    );
    zox_system(
        monster_aggro_system,
        zoxp_update,
        [in] core.Target,
        [in] combat.CombatState,
        [none] ai.Npc
    );
    zox_system(
        behaviour_system,
        zoxp_update,
        [in] combat.CombatState,
        [in] ai.DefaultBehaviour,
        [out] ai.Behaviour,
        [none] ai.Npc
    );
    zox_system_m(
        wander_system,
        !is_debug_wander,
        [in] ai.Behaviour,
        [in] transforms3.Position3D,
        [out] ai.TargetPosition,
        [in] timing.ClockDelta,
        [none] ai.Npc,
        [none] !physics.DisableMovement,
    );
    zox_system_m(
        attack_system,
        !is_debug_attack,
        [in] ai.Behaviour,
        [out] ai.TargetPosition,
        [in] transforms3.Position3D,
        [in] ai.AttackAt,
        [in] actions.ActiveAction,
        [out] ai.MoveToBuffer,
        [in] timing.ClockTime,
        [none] ai.Npc,
        [none] !physics.DisableMovement,
    );
    zox_system_m(
        attack_trigger_system,
        !is_debug_attack,
        [in] ai.Behaviour,
        [out] actions.ActiveAction,
        [out] actions.ActiveActionDirty,
        [out] core.TriggerActionA,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [out] ai.AttackAt,
        [in] timing.ClockTime,
        [none] ai.Npc,
        [none] !physics.DisableMovement,
    );
    zox_system_m(
        flee_system,
        !is_debug_flee,
        [in] ai.Behaviour,
        [in] transforms3.Position3D,
        [out] ai.TargetPosition,
        [none] ai.Npc,
        [none] !physics.DisableMovement,
    );
    /*zox_system(stay_upright_system,
        zoxp_update,
        [in] transforms3.Rotation3D,
        [in] physics3.Omega3D,
        [out] physics3.Alpha3D,
        [none] ai.Npc)*/
    zox_system(
        random_jump3d_system,
        zoxp_physics,
        [in] ?timing.ClockDelta,
        [none] ai.Jumper
    );
    zox_system(
        route_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] ai.MoveToBuffer,
        [none] ai.Npc,
        [none] (ai.FollowTarget, *)
    );
    zox_system(
        follow_system,
        zoxp_update,
        [in] Behaviour,
        [out] ai.TargetPosition,
        [none] ai.Npc,
        [none] !physics.DisableMovement,
    );
    zox_system(
        path_follow_system,
        zoxp_update,
        [in] ai.Behaviour,
        [in] transforms3.Position3D,
        [in] ai.MoveToBuffer,
        [out] ai.TargetPosition,
        [out] navi.PathWaypoints,
        [none] ai.Npc,
        [none] !physics.DisableMovement
    );
    zox_filter(others_about, [in] transforms3.Position3D, [in] transforms3.Bounds3D, [in] physics3.Velocity3D, [none] characters.Character, [none] !core.Dead);
    zox_system_ctx(
        way_round_system,
        zoxp_update,
        others_about,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] physics3.Velocity3D,
        [in] ai.TargetPosition,
        [in] navi.PathWaypoints,
        [out] ai.WayRound,
        [none] ai.Npc,
        [none] !physics.DisableMovement
    );
    zox_system_ctx(
        steer_sense_system,
        zoxp_update,
        others_about,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] physics3.Velocity3D,
        [in] navi.PathWaypoints,
        [out] ai.WaySteered,
        [none] ai.Npc,
        [none] !physics.DisableMovement
    );
    zox_system(
        steer_move_system,
        zoxp_update,
        [in] ai.Behaviour,
        [in] transforms3.Rotation3D,
        [in] navi.PathWaypoints,
        [out] ai.WaySteered,
        [out] characters3.MoveDirection,
        [out] characters3.FaceDirection,
        [none] ai.Npc,
        [none] !physics.DisableMovement
    );
    zox_system(
        npc_door_open_system,
        zoxp_update,
        [in] ai.Behaviour,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] navi.PathWaypoints,
        [none] ai.Npc,
        [none] !ai.DoorOpened,
        [none] !physics.DisableMovement
    );
    zox_filter(someone, [in] transforms3.Position3D, [none] characters.Character);
    zox_system_ctx(
        npc_door_shut_system,
        zoxp_update,
        someone,
        [in] transforms3.Position3D,
        [in] ai.DoorOpened,
        [none] ai.Npc
    );
    // last: every other says where it goes first
    zox_system(
        npc_move_system,
        zoxp_update,
        [in] ai.Behaviour,
        [in] transforms3.Position3D,
        [in] ai.TargetPosition,
        [in] ai.MoveToBuffer,
        [out] characters3.MoveDirection,
        [out] characters3.FaceDirection,
        [none] ai.Npc,
        [none] !physics.DisableMovement,
    );
}
