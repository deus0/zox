// Game
#include "fader.c"
#include "end.c"
#include "pause.c"
#include "held.c"
#include "navigator.c"
#include "ui_scale.c"
// Player
#include "respawn.c"
#include "load.c"
#include "disconnect.c"
#include "character_notice.c"
// Buttons
#include "new_game.c"
#include "realm_load.c"
#include "hold.c"

// the game's state changed (its core Dirty): the end, load, split screen and pause uis
void game_state_huds_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        game_state_end_huds(world, e, state->value);
        game_state_load(world, e, state->value);
        game_state_split_screen(world, e, state->value);
        game_state_pause_menu(world, e, state->value);
    }
}

// the player state changed (its core Dirty)
void player_state_huds_event(iter* it) {
    player_state_each(it, player_state_held);
    player_state_each(it, player_state_pause_ui);
    player_state_each(it, player_state_navigators);
    player_state_each(it, player_state_respawn_ui);
}

static void process_launch_huds(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "huds"), argv)) {
            process_arguments_huds(world, argv, 3);
        }
    }
}

// --continue (its own arg): the newest save continued at boot, a new realm if none (huds/eve/new_game.c)
static entity huds_continue_arg = 0;

static void process_launch_continue(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        if (huds_continue_arg && zox_get_link(world, it->entities[i], ArgLink) == huds_continue_arg) {
            zox_autostart_continue = 1;
        }
    }
}

void zox_events_huds(ecs* world) {
    zox_on_add(ui_scale_huds_event, [none] ui.SettingUIScale, [none] settings.Setting, [none] core.Dirty);
    zox_on_add(setting_released_event, [in] interactions.DraggableState, [none] interactions.SlideEvent, [none] core.Dirty);
    zox_on_add(terminal_resize_event, [none] huds.MenuTerminal, [none] core.Dirty);
    zox_on_add(terminal_canvas_event, [none] layouts.Canvas, [none] core.Dirty);
    zox_on_add(terminal_submit_event, [none] texts.TextInputSubmitted);
    zox_on_add(terminal_arg_result_event, [none] args.ArgResultReady);
    zox_on_add(terminal_choices_event, [none] terminals.ChoicesOffered);
    zox_observer(terminal_choice_gone_event, EcsOnRemove, [none] terminals.Choice);
    zox_on_add(game_state_huds_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(player_state_huds_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_observer(character_notice_event, EcsOnSet, [in] player_characters.CharacterNotice);
    zox_on_add(disconnect_screen_show, [none] inputs.DeviceLost, [none] players.Player);
    zox_observer(disconnect_screen_hide, EcsOnRemove, [none] inputs.DeviceLost, [none] players.Player);
    zox_on_add(tap_particles_start_event, [none] interactions.Press, [none] !interactions.SilentHold, [none] ui_containers.DataUI, [none] widgets.Icon);
    zox_on_add(hold_particles_star_event, [none] interactions.HoldCompleted, [none] !interactions.SilentHold, [none] ui_containers.DataUI, [none] widgets.Icon);
    zox_on_add(game_ui_shaders_ready_event, [none] rendering.ShadersReady);
    zox_on_add(process_launch_huds, [none] args.ArgInvoke);
    zox_on_add(process_launch_continue, [none] args.ArgInvoke);
}
