void player_terminal_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        const byte in_game = state->value == zox_player_state_playing || state->value == zox_player_state_paused;
        const entity canvas = zox_get_link(world, e, CanvasLink);
        if (!zox_valid(canvas)) {
            continue;
        }
        const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuTerminal));
        if (!menu && !in_game) {
            continue;
        }
        const byte stays = menu && zox_has(menu, Terminal);     // a game played in text
        if (menu && zox_has(menu, TerminalJustClosed)) {
            zox_remove(menu, TerminalJustClosed);
        }
        const entity field = menu ? zox_get_child_by_id(world, menu, zox_id(TextInput)) : 0;
        byte toggle = 0;
        byte escape = 0;
        int scroll = 0;
        zox_each_child(world, e, zox_id(Keyboard), e2) {
            // a Disabled one's too: XR's controllers keep the keyboard Disabled (device_switch_system)
            toggle |= keyboard_key_pressed(world, e2, zox_key_back_quote);
            escape |= keyboard_key_pressed(world, e2, zox_key_escape);
            scroll += keyboard_key_pressed(world, e2, zox_key_up) - keyboard_key_pressed(world, e2, zox_key_down);
        }
        zox_each_child(world, e, zox_id(Mouse), mouse) {
            zox_each_child(world, mouse, zox_id(ZeviceWheel), wheel) {
                scroll += zox_getv(wheel, ZeviceWheel).y;
            }
        }
        if (menu) {
            const byte hidden = zox_has(menu, Invisible);
            if (hidden && (!toggle || !in_game)) {
                continue;
            }
            if (!hidden && !stays && (toggle || escape || !in_game)) {
                if (field && input_field_focus == field) {
                    input_field_unfocus(world);
                }
                // The gameplay input phase still sees this frame's Escape press.
                zox_add(menu, TerminalJustClosed);
                set_children_render_disabled(world, menu, 1);
                terminal_restore_input(world, menu, e);
                continue;
            }
            if (hidden) {
                set_children_render_disabled(world, menu, 0);
                terminal_capture_input(world, menu, e);
            }
            if (scroll) {
                terminal_show_history(world, menu, zox_getv(menu, TerminalScroll) + scroll);
            }
            // a touchscreen has its choices to press, its keyboard when the field is
            if (field && !input_field_focus && (!stays || zox_getv(e, DeviceMode) == zox_device_mode_keyboardmouse)) {
                input_field_set_focus(world, field);
            }
        } else if (toggle) {
            const entity panel = spawn_menu_terminal(world, canvas);
            if (panel) {
                zox_link(world, panel, PlayerLink, e);
                terminal_capture_input(world, panel, e);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(player_terminal_system);
