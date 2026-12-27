#include "touchui.c"
#include "auto_jump.c"
#include "jump.c"
#include "use.c"
#include "crouch.c"
#include "orbit.c"
#include "actionbar.c"
#include "crosshair.c"
#include "game_start.c"
#include "game_end.c"
#include "camera.c"
#include "camera_look.c"

// the player state changed (its core Dirty)
void player_state_controllers_event(iter* it) {
    player_state_each(it, player_state_game_begin);
    player_state_each(it, player_state_game_end);
    player_state_each(it, player_state_camera);
}

static void auto_jump_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        auto_jump_settings(world, it->entities[i]);
    }
}

void zox_events_controllers(ecs* world) {
    zox_on_add(player_state_controllers_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_on_add(auto_jump_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        auto_jump_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
    zox_on_add(jump_pressed_event, [none] inputs.ActionJump, [none] inputs.KeyDown);
    zox_on_add(use_pressed_event, [none] inputs.ActionUse, [none] inputs.KeyDown);
    zox_on_add(crouch_toggled_event, [none] inputs.ActionCrouchToggle, [none] inputs.KeyDown);
    zox_observer(orbit_camera_mode_event, EcsOnSet, [in] cameras.CameraState);
    zox_on_add(orbit_camera_linked_event, [none] (cameras.CameraLink, *), [none] players.Player);
    zox_on_add(camera_player_state_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_on_add(actionbar_inventory_opened, [none] items_ui.MenuItems);
    zox_observe(actionbar_inventory_closed, EcsOnRemove, [none] items_ui.MenuItems);
}
