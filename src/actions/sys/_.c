#include "activate.c"
#include "character.c"
#include "select.c"
#include "hold.c"
#include "guard.c"
#include "drop.c"
#include "raycaster.c"
#include "placement_gizmo.c"

void zox_systems_actions(ecs* world) {
    zox_system_1(
        player_drop_system,
        zoxp_spawn,
        [in] inputs.ZeviceButton,
        [in] actions.DropPressed,
        [none] pickups.ActionDrop
    );
    // a frame after raycast_gizmo_system spawned the gizmo at most: it resizes the gizmo (a set, its one writer)
    //  after zoxp_update's barrier, as item_activate_system: its player's view and picked action are written there
    zox_system(
        placement_gizmo_system,
        zoxp_contacts,
        [in] actions.ActiveAction,
        [none] vrays.GizmoOwner
    );
    zox_system(
        active_action_system,
        zoxp_update,
        [in] actions.ActionIndex,
        [out] actions.ActiveAction,
        [out] actions.ActiveActionDirty,
        [none] characters.Character,
    );
    zox_system(
        active_action_restore_system,
        zoxp_update,
        [in] actions.ActiveAction,
        [out] actions.ActiveActionDirty,
        [none] bones.SkeletonOwner,
        [none] characters.Character,
    );
    zox_system(
        action_activate_system,
        zoxp_update,
        [in] core.TriggerActionA,
        [in] actions.ActiveAction,
        [none] characters.Character,
    );
    zox_system(
        action_guard_system,
        zoxp_update,
        [in] actions.ActiveAction,
        [none] bones.SkeletonOwner,
        [none] characters.Character,
    );
    zox_system(
        active_action_range_system,
        zoxp_update,
        [in] actions.ActiveActionDirty,
        [in] actions.ActiveAction,
        [none] characters.Character
    );
    zox_system_1(
        character_actions_spawn_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [none] characters.Character,
        [none] !saves.Loaded     // a character its journal restored has its starting gifts
    );
    zox_system_1(
        active_action_hold_system,
        zoxp_spawn,
        [in] actions.ActiveActionDirty,
        [in] actions.ActiveAction,
        [none] bones.SkeletonOwner,
        [none] characters.Character,
    );
}
