# Bugs
Bugs, failing and flaky tests, and play test findings. New features are in [next.md](next.md), refactors
and optimizations in [refactors.md](refactors.md). Fixed items move to [done.md](done.md), with a line on the
cause and the fix.

**Contents:**
- [Tests](#tests): [Flaky broken tests](#flaky-broken-tests), [Test fixes](#test-fixes), [Game tests to reduce](#game-tests-to-reduce), [Other test failures](#other-test-failures)
- [Play test findings](#play-test-findings)
- [Engine bugs](#engine-bugs): [Networking](#networking)
- [Game bugs](#game-bugs): [XR](#xr), [Platforms](#platforms)

## Tests
Failing and flaky tests. Each: what fails, solo or only under load, what's known.

### Flaky broken tests
Current nightly/release blockers; keep intermittent entries here until a full github run passes.

- terminal_resize (2027-01-02, windows, every run): dragging the bottom grip changes more than the height, and shrinking the panel keeps rows that no longer fit
- options_resize (2027-01-02, windows, every run in huds' own build): the options window stays 822 wide where it should get narrower
- portal_views (2027-01-02, windows, 5 of 6 runs by itself): the pictures are taken while the screen is still dark, so neither cube is bright enough to be counted (`neither cube shows`).
  The portals are right, no pixel differs. It should wait for the screen to have faded in
- outline_views (2027-01-02, windows, the cube): hangs on `the realm's body parts and the slime's mesh` before it draws anything, every run
- gpu_light_stress, gpu_mesh_views, water_block, water_splash, water_flow (2027-01-02, windows opengl): they stall as the app starts, on `the app and its shaders` or `the all air chunks to initialize`.
  One wait seen in the log is 35s inside a few frames, past the 20s allowed (shaders compiling, a guess). Comes and goes: also on the version pushed before that day's work
- split_screen (2027-01-02, windows, sam/games/menu): fails 3 of 3 with `a player's body has no mesh`, also on the version pushed before that day's work
- builder_sample (2027-01-02, windows, sam/levels/builds): `timed out waiting for: the builds and their textures`, also on the version pushed before that day's work
- dialogue_talk, dialogue_resize (2027-01-02, windows opengl, the dialogues module build): crash, every run. `viewport_clear_system` calls a gl function never loaded, likely as no window opens there.
  Both pass in the full app (`--unity`)
- network_edits_kept (2027-01-02, windows): 1 of its 7 checks fails, a save's path said with `\` where it expects `/`. The path is the same one
- file_names (2027-01-02, windows): expects paths joined and split by `/`, the engine uses `\` there (`join_paths`, `get_filename`), so 5 of its checks fail
- entity_export (2027-01-02, windows, the debug module build): `nothing is [11475]`, it can't find the entity it made, without the day's cleanup too. Likely its id printed with `%lu`, 32 bits on
  windows, so cut (src/debug/dbg/export_tst.c, read not tried)
- texture_update, texture_update_stress (2027-01-02, windows opengl, the ui module build): crash, a segfault with no backtrace, every run by itself. Both pass in the full app (`--unity`), texture_update crashes on 3ce2e5492 too
- texture_graphs, texture_noise_graph (2027-01-02, windows, the textures module build): every run. The first can't open its reference pictures (`src/textures/tst/ref`, looked for beside the test
  program), the second's pixels differ from the old generator's
- inspector_tooltip (2027-01-02, windows, the editor module build): every run, times out waiting for the row's tooltip
- gpu_mesh_grow (2027-01-02, windows, the meshing module build): 1 run in 3 stalls 20s waiting for a compute capable gl context
- window_contents_resize, scroll_corner (2027-01-02, windows opengl, the ui module build): time out every run, on the contents at 3/4 resized and the rows at the wider list's left
- many blocks edited in one frame are slow: about 640 at once take `water_flow_edits_system` 7 to 9 ms (perf_vode_edits, 2026-12-30), as each edit looks through the terrain's whole
  `WaterFlows` for its place (water_flow_add_around). One place looked up by a key, or edits with no water near left out
- perf_place (2026-12-27, seed 666, busy machine): a block placed as a chunk's edge is crossed shows after 12, 16 and 9 frames, 5 when its
  mesh was let past the budget (`src/lights/lights3/sys/gpu_mesh.c`); the limit is 15. Unseen since the stream waits half a block past an
  edge, the test stopped a quarter past and crossed nothing. Find which of edit, mesh or light the frames go to
- doorway_wedged (2026-12-28, once on github in 60 runs): a body turned 45 degrees stuck in front of a doorway, at x 7.6 as if flat against the
  wall. It passes at every steady rate from 5 to 1000 fps, with 60 runs of uneven frames, and set down up to 0.4 blocks off the middle. Its
  frames have a set length now and it says where it stuck and how it's turned: look there if it's seen again
- degreesToRadians is written without brackets (src/maths/dat/angles.c), so dividing by it gives a number some 32000 times too small: tst doorway.c does it twice, and its
  measure of how far the body turns can never fail. Write it with brackets, then see what doorway_turned says (read in the code and seen in view_model, 2026-12-30)
- doorway_turned and doorway_wedged (2026-12-29, every run, alone): the body gets square to the doorway and stops in it, at x 8.08 and 7.93.
  doorway, walked straight, passes. They fail the same without the arms by their muscles
- balance_fall (manual, 2026-12-30, 2 runs of 14, seen before bodies got up by their limbs too): the villager is hit, never falls when shoved hard and ends
  70 blocks under its floor, upright, as if it had left it before the shove. Six runs with its place written down each ten frames all passed: write it down
  again (place, velocity, `Grounded`) till one fails
- handling_world (manual) braces or not from run to run (2026-12-26): a shoved villager meets the wall at the edge of
  what makes it brace, 0 to 29 hand frames. To be redone on a bare body, from a set pose and speed
  2026-12-30: it braces, a palm 6cm off the bricks (1cm asked), the same before bodies got up by their limbs. Its 60 seconds are hardly enough headless
- npc_attacks (2026-12-22, seed 666): the npc picks Shoot, then 40 seconds pass with the player's health unchanged and it stalls.
  Another run of that seed passed when a late shot landed, so its shots mostly miss. 4 of 8 runs four at once (2026-12-25)
- walk_views (2026-12-25): fails every run since planted legs keep to their joints (fc4d6a931), crouched its feet are 3cm off the
  ground. Before it they weren't
- body_stairs (2026-12-25, four at once, before its own 30fps clock): in about half its runs the skeleton jumps up 15 to 20 blocks a second. The same before
  balance; twice in 26 runs it also climbed only 3.8 of 4 blocks, not seen in 26 before it
- xr_door (2026-12-25, four at once): about 1 run in 16 never starts playing, still loading at its limit. The same before balance
- walk_view (2026-12-31): over blocks the first person view turns 0.082 radians, over its 0.06, the same every run since it has its own clock.
  By the real one it was 0.05 to 0.15, now and then under
- walk_bob (2026-12-31): 1.45cm running every run, its most is 1.3. Older:
- walk_bob (2026-12-25, busy machine): now and then the view bobs 1.31cm running, not 1.23. The same before balance
- stream_seams_world (2026-12-22, debug build): ends at its 480s limit, still loading land; passes in release (vulkan, 2026-12-27).
  2026-12-30: a coarse chunk sometimes keeps a whole side of hidden faces, 3 of 5 finished runs, on 53f66051b too. Nothing wrong is seen, it draws faces it needn't
- quest play test (scripted, 2026-12-16, unverified): no HUD in the world (no taskbar, stats or action bar); the control
  pipe's `aim right yaw pitch` pitch unreliable.
  The headset dropped off adb before the icon and 7th tab checks
### Test fixes
Failing tests from full runs, worked through slowly; making tests smaller and faster is ongoing too (onboarding
section 7, doc/engine/tests.md). Each: what fails, solo or only under load, what's known.
- bsh/tools/maps.sh can't run on Windows (2027-01-02): it looks for `<game>-dev.bin`, the build there is `<game>-dev.exe`. The game run by hand with `--maps-slice` works
- bsh/tests/core.sh doesn't build (run_hook_terminal_command isn't in Core alone, 2026-12-27). `bash bsh/tst.sh all --module _` runs the same
  tests: take core.sh and core.c out, doc/howto/tests.md and doc/engine/tests.md name them
- window_resize_frames in the full app (`--unity`): its far edge wobbles 1-5px, the game's ui (maybe a real bug)
- xr stick facing a flat wall directly: the body's own shallow collision bounds can put the near-plane probe in the
  wall even with no stick lead; the original angled staircase wall doesn't. The head in a
  wall fades (tst xr_wall_lids); left is the body's clearance
- aesthetic_town, aesthetic_particles: the player spawns after ~80s (far 16), slower since b53bd6fac's light budgets
  (2026-12-12: over 5 minutes on llvmpipe at far 16, 1080p, a loaded machine; a full run frames them small now)
- worlds: tests on the whole game get a random world each run, so some fail only on some worlds; give a test a seed
  (zox_tst_seed in its setup, as vegetation_chunks) where its check needs a kind of land
- making them faster: the biggest test times first, a world of their own or the void where they don't need a player
  (onboarding "Small and fast"), keep the latest times to compare (doc/stats/results.md, by module: done to ui)

### Game tests to reduce
Game flow tests failing in full runs (local or ci), made game tests (`zox_tst_set_game`, out of `tst.sh all`,
`bash bsh/game_tests/run.sh <name>` runs one). Each needs a minimal test of the same check (doc/plans/tests.md,
doc/howto/tests.md), then the bug fixed there; the game test stays a tool, or goes if the minimal one covers it.
- navigator: "Start again didn't resume the game, the pause menu gone". With item_split's pause menu test: its Start
  button pressed by a navigator, the player state back to playing
- coop_homes: "player [2] spawned [1.6] blocks from the closest home's door". Which home a player gets is
  checked alone (tst home_for_player, 2026-12-23), their spot beside a shared bed is left
- physics_turn: "by physics it fell behind the mouse [0.195] of [0.640]". A body turned by physics at a fixed dt
  (physics/tst/common.c) against the angle the mouse asks for
- xr_body: "looking about the feet moved [0.048338]"; xr_lean: "the eyes went into the body [5] frames". The xr
  body in the void (zox_tst_void_setup with the xr sim's head), the head turned and leant by hand, feet and eyes
  checked, no menus or game
- camera_walk (now and then, the same seed passes and fails): "it never did: punch", its held punch never swung. Its hand
  and what it aims at set by the test, not left to the world
- third_person_inputs (ci, two runs): "touch dragged right turned the view [-0.22] radians right". The orbit
  camera's turn from a drag set by hand, its sign and size, no level or player spawn

### Other test failures
- a full path in `zox_tst_dir` on windows (`C:/...`) makes a folder named `C:` in the repo, and tests that write files fail for it (body_set, `invalid model graph`, 3 of 3; it passes with
  `tst/<name>`). Give a folder under `tst/`, tst.sh should refuse or handle the other (2027-01-02)
- tests that wait on chunks (placement_preview, place_mesh) stall on `the all air chunks to initialize` while several builds run beside them (2027-01-02, windows). placement_preview passes
  alone, place_mesh stalls the same on 3ce2e5492

- Block voxes never spawn on the test level (zox_tst_level_setup: BlocksSpawned stays off, even in the player's
  chunk), so tests of them use a no-player world of their own (doors, door_rays, gravity_cube_vode: the air chunk)
  By design, read 2026-12-22: the test level turns them off (zox_tst_level_vodes, src/vodes/_.c). Left: say so in tests.md
- tables_stream (terrains, headless) stalls in terrains' module build: "a small terrain stream step to settle (gpu
  buffers [0] ...)" (2026-12-12)
- view_character "city merchant,town merchant,village merchant,villager" with --seed 3 or 4 once drew a black background with huge
  blocks of the characters' colours while another gpu test ran; seed 3 alone again was clean (2026-12-29)

## Play test findings
- a scroll bar shows on the actionbar's end once a talk is over, all its slots fit (2026-12-29, any villager's talk)
- clothes held in the hand (shorts) fill a third of the view in first person, from your own bar as from a shop (2026-12-29)
- towns/glow_light (module suite) segfaulted once in CI (2026-12-18, run 50301845324) in getv_LightOctree, before the
  flood's neighbour voxel lock (1dc3b6def); passed 3 of 3 locally since. Watch for it again
From playing the game: confirm, reproduce in a test, then fix. Fixed ones go to done.md.

- play test 2026-12-14 evening (Quest 3, worn):
	- a street lamp is still not scaled right, about half size (being fixed)
	- terrain chunks and block voxes pop in at short distances: fade them in and out (being fixed)
	- lean isn't perfect: sometimes one foot moves instead; any body movement while leaning in real life feels off
	- block voxes leaving (their chunk's lod coarser, unloaded) still pop out: fading them out needs their deletion
	  deferred (the vodes' lifecycle: to decide); a chunk unloaded past terrain_lod_far isn't faded out either (in fog); an npc
	  hidden past terrain_lod_near still pops out (fades back in)
	- post processing still broken on the headset
	- xr height is a setting: it should be automatic, no setting
	- colours: the theme doesn't complement well, needs polish
- play test 2026-12-14 (Quest 3):
	- the 3D pointer stops early sideways (x), so you get stuck in the options window
	- talking to an npc crashed the game: not reproduced; a ray's stale canvas was fixed (9c0eec62b), to confirm
	- RT didn't attack: it should use the selected action
	- fps in play at far 10 63-69 (72 Hz then; 120 Hz now): sim 5.3ms, 3D ui draws ~2.8ms (~20 gl calls an element),
	  chunk draws ~2.8ms: batched ui or chunk draws for a steady rate
	- scripted: `goto` walks straight (stuck on the home's wall with its door shut)
	- to confirm wearing it: clothes (shorts no longer follow the arms, 2a2131aa6), arms resting with the controllers
	  asleep, leaning (both feet), the eyelids (one almond, not two), menus' size in play, slider knobs over their
	  values, a part's tooltip cut at its right edge (likely the world in front of it)
- play test 2026-12-13 (Quest 3, the control pipe):
	- the game's 3D huds (the actionbar, name labels) draw over the lids as they open and close: only the load ui
	  over them? (render order: ask)
	- looking down past ~70 degrees: the view inside the body (arms, chest's gear); in the simulator the eyes stay
	  0.05 out of both at 1.3 rad: to look at on the headset
	- the load ui's bar between "Loading" and the chunks text in 3D, gone in the load's second part
	- no keyboard in VR
	- options: Inputs lists only "Right Touch Joystick": a headset's Inputs has Stick Select instead, to check
	- multiplayer: the start cube passes through the window
	- game menus: the tab between Parts and Questlog is the Actionbar, toggling the hud already shown
	- actionbar: an empty tan bar over its slots, the Punch tooltip always shown, cut off
	- a hand ahead draws the character's arm over the menus; walking into a wall the camera against it
- play test 2026-12-13 (zoxel, F1 then the editor):
	- the hud's stat bars ("soul Lvl 1") draw over the editor menubar's open popup (New > Graph), though the popup's
	  layer is 240 and theirs ~50; the popup is clickable, it just looks covered
	- step icons tiny at the graph's fitted zoom (0.5)
- not reproduced, need how (2026-11-19, 11-20): the crack overlay missing in coop; the second player flying off
  the minimap crashed; a crash switching windows (tests coop_map_markers, navigator_inventory pass)

## Engine bugs
- [ ] `bash bsh/tool.sh view_model <a clothes graph>` never ends (2027-01-01), every core busy and nothing said: seen with loose_shirt.graph,
  before and after the models' events moved. A block draws in a second. Likely the worn thing waits for a body it isn't given. It should say so
  and quit
- [ ] a game that ends without the saving state can lose a character's save (2026-12-29): a coop player leaving, a network client leaving
  and a game ended by a journal that fails to load go to the end at once, and quitting the program goes as before (save_journal_shutdown). A
  character whose save fails there is let go with a toast, its journal as it last saved; only a leave from the pause menu waits and asks
- a character saved in an alley one block wide is on top of its wall as the game is loaded again (2026-12-30, seed 1728687416, at [-153.85 10.93 -369.22]):
  it is where it was till its land is in, then it is lifted 2.5 to 4.5 in one go. Every load does it, in a realm that was never shared too. Look at what its
  box is as it is enabled (`game_start_player_restored`) and at `physics3_box_settle`, which walks a body up out of a solid cell
- a dark column one pixel wide at the screen's left edge, from the outline pass (2026-12-28)
- the first press or tap after changing device (pad, keys, touch) only changes the device, what it was for isn't done (2026-12-28)
- vulkan's validation reports `mask_texture` bound to a colour texture where a mask of whole numbers goes, as a voxel world starts
  (zoxel and the voxels sample, 2026-12-27): ten at once, then its limit hides the rest, so whether it goes on isn't known
- [ ] outline_views (2026-12-28): with Camera Outlines on, no ring is drawn round the slime or the grass. Fails on master too, in parts' module build
- [ ] **Terrain Res changed while a world is open** (2026-12-28, read in the code, not tried): the setting writes the global `terrain_depth`
  at once. The open terrain keeps its own `NodeDepth`, but its lods (chunks3/fun/lods.c, voxel/sys/stream.c)
  and a saved character's bounds (character_io.c) read the global, so the two disagree till a new world. They
  should read the terrain's own. A saved world opened at another Terrain Res has the same trouble: its depth isn't saved with the realm
- the tooltip is 5 pixels tall at `ui_scale` 1 (`spawn_tooltip`, font 5 against a button's 16): unreadable in a small window (the tooltip sample, 2026-12-28)
- `prefab_set_mesh_indicies` does nothing, and says nothing, on an entity spawned in the same system or observer: its mesh has no
  triangles (found by the cube sample, 2026-12-27)
- a realm with one biome logs "No biomes on realm" for every tunk: `average.c` asks for two (found by the voxels sample, 2026-12-27)
- chunk_mesh_flicker fails with gpu meshing (vulkan, release, 3 of 3 runs, 2026-12-27): 68 to 84 seam cells missing for 2 to 3 frames,
  gone after (two shown meshes built again upload at their own times), and 102 to 148 faces shown dark then lit
- Xiaomi 14 (2026-12-26, a Codeberg build of `7361038df`, vulkan): terrain shows half its faces from the start, and a new game
  crashes. The Retroid is fine. That commit starts new worlds on a PC (release, vulkan, six) and an x86_64 Android emulator
  (swiftshader, one, 20 minutes). What may have done it is in
  [voxel_meshing.md](../features/voxel_meshing.md#android-bugs); the phone's crash log is needed
- A near body whose spine snaps over in a frame (SpineLean, 23 degrees) has its hips lag it 4 frames, 5cm at most, its planted
  feet carried with them: its chest's place is the full lean's at once (ik/sys/spine.c), its turn catches up (sys/bodies.c).
  tst feet_planted logs it (2026-12-25)
- The walk (sys/arm_control.c) takes y as up: its speed, fall and lean are wrong for a body standing on a wall, its feet
  (ik/sys/feet.c) go by its own up
- The nodegraph window: a node's preview below the window's edge draws outside it, only the panels are clipped (2026-12-25, bash bsh/tool.sh view_graph)
- A ray that goes into a chunk that isn't loaded keeps the last chunk's octree and reads it again from its other side, so it hits
  ground that isn't there: aimed up from a floor, a solid block in the air at the top of the loaded chunks. All 1024 rays
  aimed up did (update_chunk_for_raycast returns 0 and raycast_voxel_node, vrays/sys/chunk3_raycast.c, goes on). Found 2026-12-23 by
  perf_voxel_rays, whose rays stay in loaded chunks for it. To fix: a missing chunk is air
- A solid block replaced in one edit by one light passes (stone to a window) leaves the far side dark until something
  near it changes: a placed block never lets light in (lights3/sys/editing.c, the placing branch). Breaking it first is
  fine, as tst light_pass does (2026-12-23)
- flecs: unlinking a target that was linked before and isn't now aborts in debug for a link to many that doesn't fragment
  (`zoxd_nf_links`), i.e. unlinked twice in one merge: `flecs_sparse_remove_id` returns true for an id already removed
  (`flecs.c`, `type->count != old_type_count`). Found 2026-12-23 by the input maps, theirs fragments instead. To fix: a
  patch in our flecs fork that returns false there, a check in `links_api`
- A capsule on smooth terrain with drag passes through a thin ridge at low frame rates (2026-12-24): a move longer than its
  radius is redone from its end less `velocity * dt`, but drag took it further than that (`v g`, not `v_end dt`), so the start of the
  move isn't tested. At 10fps on the ground, thrown at 90 m/s from x 1.2, it's redone from 3.03 and a ridge at 2 is missed; at 60fps
  from 1.27, and without drag, it stops. `physics3_move_capsule`; the voxel sweep already works its start back through the drag

### Networking

- [ ] **a room on the lan never showed on another machine** (2026-12-29). Which machines isn't known. What was found, each could be it:
  - a vpn took the question, fixed since (`network_lan_vpn`): it was sent to 255.255.255.255 alone, which goes out of one network only, the one
    with the way out. To check: whether either machine had a vpn up that day
  - a firewall drops it: a host has to let UDP 12346 to 12353 in, and a client's can drop the answer, as it asked everyone and one replies. To
    check: the same two machines with those ports allowed on both. An address typed in would get past the client's, not the host's
  - our Android builds don't ask for `android.permission.INTERNET` (SDL's manifest has it commented out), so a phone or headset gets no socket. To
    check: `unzip -p <apk> AndroidManifest.xml | tr -d '\0' | grep -ao 'android.permission.[A-Z_]*'`. As a host it may need a multicast
    lock too (`CHANGE_WIFI_MULTICAST_STATE`), wifi can leave broadcasts out without one
  - an empty list only says Looking for rooms: it should say which networks it asks on, and what can be in the way
- [ ] a client of another build joins and is told nothing (2026-12-29, read in the code): its menu goes back to the list, only its log says why, and
  the host keeps a peer for it for 15 seconds. To check: register one more packet type in one of two programs
- [ ] a client that joins while the host has no character (dead, not spawned yet) never sees the host (2026-12-29, read in the code): the host's
  peer packet is sent only with the welcome (`net_room_system`). To check: a host in `network_lan` that gets its `NetTransformLink` after the join

## Game bugs
- [items] the game crashes as it starts when a hat's model file is not found: `equips_realm_spawn_system` (src/characters/sys/equipment.c) gives a tag and stats to an item that was not made. The
  log line about the file is there, a check after each spawn is what is missing (2026-12-30, 13 starts of 13 without the game's files, the cause read not run)
- [lights] an edit can leave a voxel a step too bright (2026-12-26): a roof put over a floor in lights' chunk fixture, about 2 in 5 runs the
  voxel at 10 0 10 keeps 239 where light made afresh gives 223. Always the same voxel, so an order of the darken and flood
  passes on workers (src/lights/lights3); tst settings_live lights it afresh first
- [lights] Smooth Lights off (a debug setting) stops new chunks showing: `build_smooth_lights_system` returns before their colours are
  marked done, so their meshes never upload (2026-12-26, read not run)
- [realms] a realm generated again: whether its skills and items are made twice isn't checked (its stats, sun, biomes and
  instruments aren't). Only a test does it, so it can wait
- [blocks] a glowing block placed fades in dimmer than it ends, and cracked it is as dim: the vox standing in for it (`BlockStandIn`) has no glow in
  its colours (2026-12-27, tool view_hits)
- [towns] the aesthetic_town tool (readme shots, bsh/tools/view_town.sh) stalls loading at "near loaded 38/153" (far 16,
  vertical 8, seeds 375758414 and 666); the same on 90790d94a, so from earlier work (found 2026-12-22)

### XR

- XR lag, what's left (the frame's start and the hands' timing are fixed, see done.md): needs a headset to confirm;
  if it's still laggy, read the headset's frame timing log ([XR] fps, openxr/render.c)
- multiview: the world moved with the head on the headset (with real tracking); off by default, on by
  `adb shell setprop debug.zoxel.multiview 1`; render and submit poses checked equal, a moving head test to finish

### Platforms

- Steam Deck controller (from the old bug list, unchecked since): R3 acts as start. Its triggers may be fixed
  (2026-12-27, read as half pulled at rest)
- Window decorations (the SDL window's edge) are missing in windowed mode on the Khadas: test an sdl window and a
  wayland window, maybe compile sdl ourselves
- Web: the debug build was stuck loading a game because it combined -O0 with unconditional verbose logs. web.sh now
  uses -O1, keeps ordinary debug logs and makes verbose opt-in. Needs browser verification (Emscripten is unavailable
  locally); bsh/devops/web.sh --release --logs remains the known path meanwhile
