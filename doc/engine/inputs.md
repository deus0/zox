# Inputs: actions and their readers (audit 2026-12-19, updated 2026-12-23)

How a player's devices reach the game today. The plan to make it fewer and cleaner: [plans/inputs.md](../plans/inputs.md).
The modules' rules (navigators, touch, the 3D pointer): [modules/inputs.md](../modules/inputs.md).

## The pipeline today

- **Devices** (`inputs`): a keyboard, a mouse, a touchscreen, a gamepad (SDL's, `apps/sdl/inputs`), an XR controller a
  hand (`xr/pre/controller.c`, tagged `Gamepad`). Each a child of its player, `Disabled` while another device mode is on
  (`device_switch_system`).
- **Zevices**, a device's children: a button (`ZeviceButton`, a byte of flags: held, pressed and released this frame),
  a stick (`ZeviceStick`), a pointer (`ZevicePointer`, `ZevicePointerRight`, `ZevicePointerDelta`, `ZeviceWheel`).
  Which one it is: `DeviceButtonType` (`zox_btn_*`, `zox_key_*`, `zox_device_stick_*`).
- XR is already a gamepad to the rest of the engine: its buttons are `zox_btn_*` zevices, written by
  `xr_controllers_system` from the runtime (a headset's or the simulator's). The simulator maps keys to those buttons.
- **Actions** ([below](#the-action-layer)): what an input means, filled from bindings. A player's own controls read them;
  the ui's readers, the free camera's moves and the debug keys walk their player's devices and zevices and match keys
  and buttons themselves, each with its own copy of the two loops. The character's `TriggerActionA/B/E` (core) and `TriggerJump` are set by the readers.

## Actions and their readers

One row an intent. Bindings: keyboard and mouse | gamepad (XR's controllers the same) | touch. Readers: the systems that
match the raw zevices for it; "action" beside one that reads its action instead.

| Intent | Keyboard, mouse | Gamepad, XR | Touch | Readers |
|---|---|---|---|---|
| move | W A S D | left stick | left joystick | `player3d_move_system`, `controller2_move_system` (action, both), `free_camera_move_system` (keys only), XR roam (`xr_render_system`, the runtime's stick) |
| look | mouse delta (locked) | right stick | right swipe or joystick | `player3_rotate_system`, `orbit_camera_system`, `free_camera_rotate_system` (no stick) (action, all three), XR roam |
| run | left shift | X held | none | `player3d_run_system`, `controller2_move_system` (action, both); shift speeds the free camera |
| crouch | left control held | L3 toggles (not XR: no such zevice, the body crouches) | none | `player3d_crouch_system` (action, held), `crouch_toggled_event` (action) |
| jump, swim | space | A held | jump button | `player3d_jump_system` (action; a tap kept on it, `jump_pressed_event`); the button adds `TriggerJump` itself (`button_event_jump`), the character answers both |
| fly up, down | E, Q (fly mode) | none | none | `player_fly_system` (action); Q E also move the free camera |
| primary (`TriggerActionA`) | left button held | RT held, XR's right trigger | attack button | `player3d_primary_system` (action, held; first and third person); `button_event_attack` |
| use, talk (`TriggerActionB`) | right button pressed | LT pressed, XR's left trigger (its own ray) | speak button | `use_pressed_event` (action); `xr_hand_use_event`; `button_event_speak`. `player_talk_system` finds who it talks to |
| leave a dialogue (`TriggerLeave`) | escape | none | none | `player_pause_system` (action, `MapDialogue`) asks, dialogues' `leave_event` leaves it |
| action step | wheel (locked, not in third person) | LB, RB, dpad left and right (XR: LB RB only) | tap the icon | `actions_shortcut_system` (action) |
| action pick | 1 to 0 | none | tap the icon | `actions_shortcut_system` (action), `touch_select_action` |
| drop one, held the stack | G | d-pad down (not XR: no d-pad) | none | `drop_pressed_event`, `player_drop_system` (action) |
| pals | F | dpad up | none | `pals_call_system` (action) |
| camera mode | F2 | R3 (not XR) | none | the game's action (zoxel's `camera_mode_zoxel_event`: first person and third, back and forth; other games have none) |
| camera zoom | wheel (locked) | none | none | `orbit_zoom_system` (action; third person) |
| free camera | F1; right button roams | none | none | `free_roam_toggle_system` (action), `free_camera_toggle_system` |
| look and fly in an editor's viewer | right button held: the mouse, W A S D, Q E, the wheel for speed; the wheel alone | none | none | `view_hold_event`, `view_look_system`, `view_fly_system`, `view_lift_system`, `view_dolly_system`, `view_speed_system` (action, all; `MapViewer` on while the mouse is on one, `MapViewerHeld` while it's held) |
| pause (and play on, paused) | escape, enter | start (XR: menu) | pause button | `player_pause_system` (action); `button_event_pause_game` |
| game menus | R | Y | menus button | `player_pause_system` (action); `button_event_game_menus` |
| ui navigate | arrows (off: `keyboard_navigation_mode`) | any stick, dpad | none | `element_navigation_system`, `navigation_slider_system` (stick x) |
| ui click | left button; enter (off) | A; XR trigger on its ray | tap | `zevice_click_system` (pointers, A), `device_click_system` (A, navigators), `keyboard_click_system` (enter); `element_raycast_system` (a finger let go hits nothing) |
| ui right click | right button | none | none | `zevice_click_system` |
| ui back | escape | B (released), B (pressed) | none | `keyboard_cancel_menu_system`, `cancel_menu_system`, `navigator_shift_system` (`navigator_back`), `input_field_system`, `chest_player_escaped`, `player_terminal_system` |
| ui step uis, tabs | none | LT RT, LB RB | none | `navigator_shift_system`, `navigation_tabs_system` |
| ui pan, zoom, scroll | right drag, wheel | a stick, LT RT | drag | `pan_view_input_system`, `navigation_pan_view_system`, `scrollview_wheel_system`, `scrollview_stick_system` |
| ui drag, slide | left button held, moved | none | finger held, moved | `dragger_end_system` (the delta, the release), `scrollbar_track_press_system`, `dock_drag_event` (the release docks) |
| join, leave (main menu) | none | A, B (another gamepad) | none | `player_join_system`; A kept from switching mode (`gamepad_a_joins`) |
| XR navigator | none | L3 and R3 together | none | `xr_controllers_system`, from the runtime, not the zevices |
| terminal | backquote, escape, up, down | none | none | `player_terminal_system` |
| window, fog | F11, F10 (fullscreen, maximize), F8 (debug) | none | none | `qol_shortcuts_system` |
| debug, editor keys | Z (any build), F, Y, U, N, X, C (debug builds) | none | none | `KeyDown` observers (`zoxel_key_down_event`, `editor_key_down_event`) |

Scripted input comes in at three levels: the fake keyboard and mouse (`zox_keyboard_fake`, `zox_mouse_fake`: devices,
the right level), `player_script_stick` and `player_script_turn` (added inside the move and rotate systems) and
`xr_script_*` (the XR runtime's buttons, sticks and poses).

Not intents, but they read zevices too: `virtual_joystick_system` (a finger's hold moves the touch stick, filling its
`ZeviceStick`), `mouse_constrain_system` and `mouse_texture_system` (`MouseLock`), `xr_hand_ray` (a hand's pointer) and
the control pipe's reports (`debug/ins/control.c`).

## Problems, worst first

1. **The ui's readers match devices themselves.** They, the free camera's moves and the debug keys walk devices then
   zevices, each with its own keyboard branch, `Disabled` checks, `Finger` skips and terminal check (`player_terminal_open` in 2 places). A
   binding lives in the system that reads it, so rebinding, a new device or a fix is one edit per system. What a
   player plays with reads its actions.
2. **Readers disagree on the same intent.** Gamepad B backs out on release in `cancel_menu_system`, on press in
   `navigator_back`, which then has to repeat `cancel_menu_system`'s lookup (`navigator_selection_closes`) to stay out of its way.
3. **One input, two meanings at once.** Escape is read by six systems; their order decides what wins (`TerminalJustClosed`, player states and
   `keyboard_take_keys` each guard one case).
4. **Three UI click systems.** `zevice_click_system`, `device_click_system` ("todo: reuse zevice_click_system") and
   `keyboard_click_system` ("basically a copy of device_click_system") press, release and drag the same way.
   `keyboard_click_system` never runs: `keyboard_navigation_mode` is only turned on by
   `key_down_toggle_keyboard_navigation`, which nothing calls. Two cancel systems (`cancel_menu_system`,
   `keyboard_cancel_menu_system`) for one intent.
5. **Two free cameras.** The desktop's (`free_camera_move_system`, `free_camera_rotate_system`: keys and mouse only,
   no stick) and XR's roam (`free_roam_step`: sticks only), two toggles on desktop (F1, the right button).
6. **The backend's index read as the button.** `element_navigation_system` matches the dpad by `RealButtonIndex` (SDL's
   button number), every other reader by `DeviceButtonType`; it works only because SDL's numbering is `zox_btn_*`'s. The
   XR navigator toggle reads the runtime, not its zevices (XR's controllers have no L3 R3 zevices).
7. **Duplicate helpers.** The button flag step: `process_input_button`, `get_button_click_state` (the mouse's, leaves
   the frame flags to `reset_button_state`). `player_button_pressed` (ui navigation), `device_button_down` (inputs) and
   `keyboard_key_*` each find a button. Two gamepad spawners: `spawn_gamepad` (the old joystick layouts, its caller
   commented out) and `spawn_gamepad_new`.
8. **Orphaned debug keys.** `key_down_toggle_streaming` (F3), `test_fall_through_terrain` (P),
   `key_down_toggle_npc_movement` (F7), `key_down_toggle_keyboard_navigation` (TAB), `toggle_inspector_player` (I, O),
   `toggle_sound` (M), `test_spawn_chunk_terrain` (H), `test_key_element_front2D` (O) and others take a keycode from a
   key-down hook list that's gone; nothing calls them.
9. **Touch buttons skip the input.** The attack and speak buttons set the character's state from a click event,
   not through the readers, so the rules (movement locks, the camera mode) differ by device.
10. **Readers disagree on which devices count** (found 2026-12-23). `qol_shortcuts_system`, `player_terminal_system` and
   the `KeyDown` observers read a `Disabled` device too, the others only an enabled one. Only the wheel's bindings
   ask for the locked mouse (`InputBindingLocked`): look takes an unlocked one's, so with the terminal
   open the mouse still turns the view.
11. **A free camera only moves some of the keys.** WASD leave the character alone (`player3_walks` checks the
   camera), space still jumps it.

## The action layer

Actions in `src/inputs`, general, a player owning one: `InputActions`, its children the actions, zevices found by their
own tag (`ActionJump`), filled once a frame by `input_actions_system` from the **input maps** that are on: a map is a
tag (`MapGameplay`), its bindings the tag's children. The base map is picked by the player's state, overlays (a text
field, the terminal) put on and off by their owners; the highest map that binds a key takes it, so escape or B means
one thing in each and no reader checks the terminal. A camera's map is one: `MapOrbitCamera`, on in third person, takes the wheel to zoom. The readers move over one at a time:
[plans/inputs.md](../plans/inputs.md).

- an action of a module's: its tag, then as the module's imported
  `add_input_action(world, zox_id(ActionWave), 1, 0)` (a button; 0, 1 an axis; before the first player, theirs are its
  prefab's children) and
  `bind_key(world, zox_id(MapGameplay), zox_id(ActionWave), zox_key_g)` (`bind_button`, `bind_input` for the rest)
- its reader: a system with `[in] inputs.ZeviceButton, [none] zoxgame.ActionWave`, its player by
  `get_input_action_player`, or an observer of its press: `zox_on_add(wave_event, [none] zoxgame.ActionWave,
  [none] inputs.KeyDown)` (zoxel/src/eve/camera.c); several at once by `get_input_button(world, player, zox_id(ActionWave))`
- a push is a rate (a stick's, `ZeviceStick`) or pixels (`ZevicePointerDelta`: a mouse's, a finger's swipe not begun on a
  ui). `ActionLook` has both, bound in the global map too: a free camera turns in any state. A wheel pushes a stick by its
  notches (`ActionZoom`)
- a binding can count only at times: `InputBindingLocked` while its mouse is locked (the wheel's),
  `InputBindingOffUi` while its device points at no 3D ui (RT, LT: an XR hand's trigger clicks the ui its ray is on)
