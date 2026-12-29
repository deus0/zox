// tst: window_back, a gamepad in a window that takes its player's controls gets out of it, whichever state it's put in (asleep, looting)
//  - playing, nothing's selected. In the window its own button is, and B closes it as its close button does
//  - run: bash bsh/tst.sh window_back
static void zox_tst_window_back_close(ecs* world, ClickEventData event) {
    zox_delete(zox_get_parent_by_id(world, event.clicked, zox_id(Window)));
}

static byte zox_tst_window_back_ready(ecs* world) {
    static const byte states[] = { zox_player_state_sleeping, zox_player_state_looting };
    static int step, turn;
    static entity window;
    zox_tst_progress(turn * 10 + step);
    switch (step) {
        case 0:
            zox_tst_waiting = "the fixture canvas";
            if (!zox_tst_ui_fixture_canvas(world)) {
                return 0;
            }
            if (!turn) {
                zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
                zox_remove(zox_tst_pad, Disabled);
                zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
            }
            player_state_to(world, dbg_player, zox_player_state_playing);
            break;
        case 1: {
            zox_tst_waiting = "nothing selected while it plays";
            if (zox_has(zox_tst_pad, Navigator)) {
                return 0;
            }
            SpawnListElement elements[1] = { { .text = "Stay" } };
            player_state_to(world, dbg_player, states[turn]);
            window = spawn_window_list(world, prefab_window, dbg_player, "Window", 16, 16, (ClickEvent) { &zox_tst_window_back_close },
                1, 0, 0, zox_huds_window_alignment, zox_huds_window_anchor, byte2_single(4), NULL, elements, 1, 1).x;
            break;
        }
        case 2: {
            zox_tst_waiting = "the pad in the window";
            const entity target = zox_getv(zox_tst_pad, Target);
            if (!zox_valid(target) || zox_get_parent_by_id(world, target, zox_id(Window)) != window) {
                return 0;
            }
            zox_tst_check(!zox_has(target, CloseButton), "its close button is selected first");
            zox_tst_pad_held[zox_btn_b] = 1;
            break;
        }
        case 3:
            zox_tst_pad_held[zox_btn_b] = 0;
            break;
        case 4:
            zox_tst_waiting = "B to close the window";
            if (zox_alive(window)) {
                return 0;
            }
            step = 0;
            return ++turn == sizeof(states);
    }
    step++;
    return 0;
}
