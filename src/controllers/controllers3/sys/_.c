// controller
#include "crouch.c"
#include "run.c"
#include "movement.c"
#include "rotation.c"
#include "orbit.c"
#include "jump.c"
#include "auto_jump.c"
#include "primary.c"
#include "flying.c"
#include "shortcuts.c"
#include "actions.c"
#include "talk.c"
#include "head_camera.c"
#include "raycaster.c"
#include "walk.c"
#include "freeroam.c"
#include "cameras.c"

void zox_systems_controllers3(ecs *world) {
    zox_system(
        player3d_crouch_system,
        zoxp_update,
        [in] inputs.ZeviceButton,
        [none] inputs.ActionCrouch
    );
    zox_system(
        player3d_run_system,
        zoxp_update,
        [in] inputs.ZeviceButton,
        [none] inputs.ActionRun
    );
    zox_system(
        player3d_move_system,
        zoxp_update,
        [in] inputs.ZeviceStick,
        [none] inputs.ActionMove
    );
    zox_system_character3_move(world);      // after the input: a character walks and turns by what it wants (characters3)
    zox_system(
        player_fly_system,
        zoxp_update,
        [none] players.Player
    );
    // after physics moved its target (zoxp_follow_sync, a barrier), before the camera's matrix: aimed at where the
    //  character is drawn, not where it was (before physics, the camera shook as it walked)
    zox_system(
        orbit_zoom_system,
        zoxp_follow,
        [in] inputs.ZeviceStick,
        [none] controllers3.ActionZoom
    );
    zox_system(
        orbit_camera_system,
        zoxp_follow,
        [in] inputs.ZeviceStick,
        [in] inputs.ZevicePointerDelta,
        [none] inputs.ActionLook
    );
    zox_system(
        player3_rotate_system,
        zoxp_update,
        [in] inputs.ZeviceStick,
        [in] inputs.ZevicePointerDelta,
        [none] inputs.ActionLook
    );
    zox_system(
        player3d_jump_system,
        zoxp_update,
        [in] inputs.ZeviceButton,
        [in] ?controllers3.JumpPressed,
        [none] inputs.ActionJump
    );
    zox_system(
        player_auto_jump_system,
        zoxp_update,
        [in] players.PlayerState,
        [none] players.Player
    );
    zox_system(
        actions_shortcut_system,
        zoxp_update,
        [none] players.Player
    );
    // a frame old action at most when a use is pressed with it (eve/use.c)
    zox_system(
        player3d_primary_system,
        zoxp_update,
        [in] inputs.ZeviceButton,
        [none] inputs.ActionPrimary
    );
    // flying (free roam, F1): debug builds only
// #ifdef zox_debug
    zox_system(
        free_roam_toggle_system,
        zoxp_update,
        [in] inputs.ZeviceButton,
        [none] controllers3.ActionFreeCamera
    );
// #endif
    zox_system(
        place_camera_head_system,
        zoxp_update,
        [none] bones.Skeleton,
        [none] bones.SkeletonUpdate,
    );
    // after the walk's bob (arm_control_system, zoxp_update), before the hierarchy places the camera
    zox_system(
        head_camera_bob_system,
        zoxp_follow,
        [in] bones.WalkBob,
        [none] bones.Skeleton,
        [none] ik.LookLean
    );
    // before the hierarchy places it with its head, for the next frame's rays (chunk3_raycast_system)
    zox_system(
        player3_raycaster_system,
        zoxp_follow,
        [in] transforms3.Rotation3D,
        [none] players.PlayerCharacter
    );
    // Shortcuts
    zox_system(
        qol_shortcuts_system,
        zoxp_update,
        [none] players.Player
    );
    // after the uses are, its answer is asked by TriggerTalk (block_activate_system's are a door's)
    zox_system(
        player_talk_system,
        zoxp_update,
        [in] core.TriggerActionB,
        [none] !raycasts.RaycastHanded
    );
    zox_system(
        walk_state_system,
        zoxp_update,
        [out] bones.WalkState,
        [none] bones.Skeleton
    );
    zox_system(
        player_pause_system,
        zoxp_update,
        [in] players.PlayerStateDirty,
        [none] players.Player
    );

}
