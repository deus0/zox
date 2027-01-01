# Tests
- all test todos go here, but the engine tests to remake: [engine_tests.md](engine_tests.md)

- [ ] a test over 10 seconds fails the run: `bsh/tests/all.sh` only prints them till these are shorter or manual (CI 2026-12-26):
  coop_join_continue 35, gpu_restore_game 28, touch_actions 16, xr_multiview 13, taskbar_lifecycle 12, network_join_game 12,
  xr_icons 11, player_camera 11 (2026-12-27 here: taskbar_lifecycle 6, player_camera 13, its void player takes 7 of them)
- [ ] waits for seconds or frames, 331 in tests, a step or a frame count held to a number with them (2026-12-31, `grep ^waits doc/stats/lint_style.txt`): each waits for the thing itself
  instead, a file at a time, its count saved down (`bash bsh/lint/style.sh --save`)
- [ ] `continue_game` and `coop_join_continue` wait for a main menu that cube has none of, so they always time out (2026-12-31). A bare test in huds: `--continue` given, the newest save is the one opened
- [ ] `npc_attacks` waits for a player to spawn in a world that cube has none of, so it always times out (2027-01-01). A bare test in npcs: a bare character with a collider hits the npc, and it hits back
- [ ] in cube `coop_map_markers`, `coop_map_markers_flight`, `split_screen_huds` and `name_labels` wait for a character or a camera it has none of, and
  `block_views` is a slow tool a run by name cuts off at 200s (2027-01-01). Bare tests for the first four
- [ ] `ui_scale_kept` fails in cube (2027-01-01): half the UI Scale it began with gives a held item 10 across, the scale it began with 5,
  after 16 at boot. `ui_scale` at boot isn't what the setting gives back, by the window's size or a real fault of the setting. Find which
- [ ] these wait for a game's menu, character or view that cube has none of (2027-01-01): `end_game_cleanup`, `exit_game`, `saving_screen`,
  `menu_flow`, `split_screen`, `split_screen_game`, `ui_leaks_long`, `view_hits`, `xr_list_scroll`, `xr_door`, `xr_door_down`, and
  `camera_walk` with its `_hitch` and `_third` end with no result. A bare test for each rule no other test asks
- [ ] `lod_flyby` only logs its blinks, pops and holes, so it passes on a blank screen (2027-01-01): a tool, for dbg/, or given limits it can fail by
- go through each module, by module, and look at tests
    - do they test design or engine mechanics?
    - are they minimal and asserting useful things?
    - do they cover edge cases deterministically?
- test design: is there a way to include fail inputs too
    - failure run too?
- Micro tests
    - run systems and entities manually when testing systems logic
    - doesnt test phase ordering just smaller ones
    - make a failure case too
- run same runner for all module

- 11 test files still save a `.bmp` and load it back to read its pixels, the rest read the screen with `zox_tst_screen` and keep a failure's picture with `zox_tst_look`. Left: the ones a bsh tool reads the .bmp of (model_views and gpu_mesh_views and gpu_light_views and body_views and ik_poses and poly views and glow_views and terrain_meshing_view), and sea_level_view and xr_portals and slime_tentacle and outline_views, which time out or close before the test finishes with or without the change (one each to fix first)

## Movement on a fixed clock
These measure movement on the machine's clock, so a busy one can change their numbers: step them by a fixed time
([howto](../howto/tests.md#movement-is-measured-on-a-fixed-clock)). Found 2026-12-25 by reading their checks, none run for it.
- [ ] `walk_view`: the camera's turn and snap in a frame, how far it dips
- [ ] `walk_views`: the head's bob, the stride and the foot's height
- [ ] `physics_turn`: how far its first frame turned, its spin after
- [ ] `punch_wind_up`: the hit within two frames of its mark, the hand's reach
- [ ] `swim`: how fast it sinks, how high it swims up
- [ ] `auto_jump`: only how high and far it got, less likely to change

Over 10 seconds:
- [ ] `walk_bob`: 18 seconds on a busy machine, it spawns a player; its bob on a bare skeleton (src/bones/tst/walk_body.c)
