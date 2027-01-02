# Tests
| `wear_hang` | a box of cloth round hips and under them, a grid set by hand, cut into four pieces of three bones | each voxel under the middle of the hips is of a bone and in its box, the boxes of a piece meet | `bash bsh/tst.sh wear_hang` |
| `wear_fit` | four bodies of boxes (thin, wide with an arm against its side, long in the leg, wide over small hips) and a cloth whose graph is a wear node and an edge | the edge is at the end of each arm's own cloth and on no other part, no voxel of skin out in the air under it, none of it joins two parts that aren't, a cloth a body and one body like another gets the same | `bash bsh/tst.sh wear_fit` |
| `cloth_shell` | cloth let fall on hips and a leg with an arm hanging where it would be, a grid set by hand | it goes round the arm on its inside with room between, and is closed in every row | `bash bsh/tst.sh cloth_shell` |
| `cloth_drape` | a wide box over a narrow one and a tube of cloth let fall on them, a grid set by hand | it hangs straight from the wide one, is in neither, the same again is the same, and the threads round it meet | `bash bsh/tst.sh cloth_drape` |

A test runs the real program: it boots a game or a sample, waits for the world to be ready, checks it, and exits.

```bash
bash bsh/tst.sh list                     # every test
bash bsh/tests/core.sh                   # build and run only Core and Flecs (Linux)
bash bsh/lint/base.sh                    # pure base-library tests: standard C, no ECS or game
bash bsh/tst.sh player_spawn             # build debug, run one
bash bsh/tst.sh all                       # parallel shards, one per two cores (zox_tst_jobs=<n>), before every commit
zox_tst_jobs=8 bash bsh/tst.sh all        # override the worker count; timing guards scale with parallel load
zox_tst_jobs=1 bash bsh/tst.sh all        # run serially
bash bsh/tst.sh stream_npcs --repeat 5   # intermittent bugs
bash bsh/tst.sh <name> --gdb             # a backtrace on a crash
bash bsh/tst.sh <name> --nobuild         # rerun without building
bash bsh/tst.sh vulkan_clear --vulkan    # the vulkan build (tst/bin/tst_vulkan), on lavapipe, --release: tst/bin/tst_release_vulkan
bash bsh/tst.sh all --vulkan-suite       # the tests on both backends (zox_tst_set_vulkan) on the vulkan build
```

As many runs go at once as the machine has room for, whatever the worktree: `bsh/tst.sh` waits by itself, first come first
served, while the processor's over 75% busy or under 2GB of memory is free, a build's or a played game's use counted
(`bsh/tests/slot.sh`). One can always run. At most half the processor's threads, `zox_tst_slots=<n>` sets another most.
The whole suite and `perf_` tests wait for the others and run alone, so nothing runs beside a measurement. One run at a time in a worktree, its builds share a folder.

- `zox_tst_dir=<dir>`: tst.sh writes logs and test files there instead of `tst/`, and builds to `tst/bin/tst_<dir>/`
  instead of `bin/<game>_*_dev/` (`zox_tst_out=<name>` names that build), i.e. to keep two runs in one checkout from
  rebuilding each other's binary.

- Exit code 0 is a pass. A failed run's log is kept: `tst/<name>_failed_*.log`.
- `bash bsh/tst.sh all --shard 2/8` runs the second of eight even parts (by the times in [tests.md](../stats/tests.md)),
  `--skip <name>` leaves one out. `--engine-suite` and `--game-suite` are its two halves: src/'s tests, and gam/<game>/'s own. `all` writes each result to `tst/results.tsv`: name, seconds, PASSED or FAILED,
  and why a failure failed (its timeout or stall, else its first error, else how it was killed).
- `bash bsh/tst.sh lint` runs every lint that reads the source (conventions, raw flecs, globals, links, maps), 7 seconds,
  before a push.
- `bash bsh/tst.sh lint_builds` checks compilation and linking. On Windows it checks OpenGL and Vulkan.
  On Linux it checks headless, OpenGL, and Vulkan for each available Linux architecture, plus Windows
  through MinGW when installed. The Linux runner reports when Vulkan headers are missing. It also checks `make run`'s
  build (`--logs --timings`) and that the flecs patches apply, its first step. Run it when one of those changed: the test
  run skips it.
- `bash bsh/build.sh <game> --check --vulkan --out lint_local` uses the release defines with optimization
  and link-time optimization disabled. It links an executable without staging runtime files.
- Tests run hidden (`--background`), silent, with software rendering, capped memory and a timeout.
- tst.sh builds `--debug --logs`. Testing a `--profiler` build with `--nobuild` adds merges (pipeline_syncs fails on it)
- Tests run on `--tiny` terrain, ones in `medium_tests` (bsh/tst.sh) on `--medium` (far lods to compare), ones in
  The on-demand [town screenshots](tools.md#town-screenshots) use far and tall terrain (--vertical 8),
  little fog, 1080p, and seed 375758414. The [particle GIF](tools.md#particle-gif) shares the
  capture settings and defaults to tiny terrain. Both captures are excluded from `tst.sh all`.
- Tests render in software (mesa llvmpipe, offscreen). The egl device is picked by machine: 0 on x86, 2 on the
  arm board. Override it with `zox_tst_egl_device=<n>` ("Invalid EGL device is requested" means a wrong one).
- Tests use their own settings (defaults, i.e. Block Res 4). To run like real play, copy real ones in:
  `zox_tst_settings=$HOME/.config/zoxel/settings.cfg bash bsh/tst.sh model_views` (a finer Block Res doubles every model).
  Load tests also take `zox_tst_save=<realm folder>`, a copy of a real save.
- Web tests (`bash bsh/tests/web_tst.sh [names]`, [DevOps](devops.md)) run in headless chromium, swiftshader's webgl, with
  `--tst-timescale 2`. `zox_web_tst_cpu=<n>` slows the page's cpu n times, as ci or a slow machine:
  `zox_web_tst_cpu=8 bash bsh/tests/web_tst.sh --nobuild player_spawn` (8 is slower than ci). `zox_web_tst_args` and
  `zox_web_tst_timeout` (180s) change the game's args and the browser's limit.
- Android tests (`bash bsh/android/tst.sh`, [Android](android.md#smoke-tests)) run the native `render_smoke` and
  `terrain_smoke` on an adb device, then minimize and restore the app. CI uses an x86_64 emulator; Waydroid and phones
  work locally.
- `make run` is the release build, tests the dev one: a release-only bug needs the release binary (`make prerelease`).
- The harness is [src/_/tst/_.c](../../src/_/tst/_.c), the runner [bsh/tst.sh](../../bsh/tst.sh).

## Timing-sensitive tests

**Tests are minimal and deterministic, and go by events, not time** (2026-12-25). In this order:

1. Call the function, or run the system itself (`zox_run(world, zox_id(name))`), and check at once: no frame in between
   (`tst portal_link` `portal_save` `portal_skill`, each whole in one frame).
   - The entity needs every term of the system's query (its `sys/_.c`), the `[none]` tags too (`LayoutSizeUpdate`):
     without one the system doesn't see it and nothing changes
2. What moves by time is run at set times: `zox_tst_animation_run_at` for a tween, `zox_delta_time` set round a system's run,
   the fixed clock for physics (`zox_tst_clock_prepare`, `tst portal_traverse`).
3. What another thread or the gpu does is waited on by its event: the shader linked, the chunk made, the tag gone. No limit
   of its own beside it: the test's timeout is the limit, `zox_tst_waiting` says on what.

A test that passes alone and fails in a full run waits on time, not on what it needs. Reproduce it under load first:
`for i in 1 2 3 4 5 6; do bash bsh/tst.sh <name> & done; wait` (6 copies at once). Then:

- **Wait on the condition, not frames or seconds**: the mesh drawn, the chunk loaded, the click taken, the clock's time.
  A frame count or a timer that's enough alone runs out on a loaded machine (a camera's blur eased back, not 1s;
  a block's health, not 1.5s a break).
  `bash bsh/tst.sh lint_style` fails on a new one (`t < 2`, `frames < 60`, `step == 20`), the ones there today are on [a page](../lint/waits.md).
- **Progress on the condition too**: `zox_tst_progress(value)` with what the test is waiting for (chunks loaded,
  a life counting down, calls made). Its stall check fails a test whose value hasn't changed for
  `zox_tst_stall_seconds` and says what it waited on (`zox_tst_waiting`); a frame count as progress never stalls,
  it only times out.
- **Settled, not first seen**: judge terrain once it has stopped changing for a few frames (`tst terrain_playtest`), not on its first frames while chunks still swap detail.
- **Its own things**: parallel copies share nothing but the machine; a test that finds things by a fixed id or the
  first row can find another's (`tst network_join_game`: each room's id is its port).
- **A flaky test is redone, not rerun** (2026-12-23): minimal, and the same answer every run. A function or an event called
  directly, plain values or a few entities, a fixed step and seed. A rerun only unblocks today.
- **Simulated input a step at a time**: only where input is what's tested. Set the device, run the system that reads it,
  check at once (`tst input_bindings`). A press left for some later frame can land on a redraw and be lost: elsewhere
  click by the event itself, `on_element_clicked` (`tst nodegraph_values`).
- **The smallest fixture**: a test that boots a game to check two doors waits on the whole game under load
  (`tst door_rays` now runs on the air chunk, 110s to 1.3s).
- **Prove it**: break the behaviour, see it fail with a message that says why, restore. Then 6 copies x 2 rounds.

## Writing one

A test is two functions in a module's `tst/` folder, registered in the module's import:

```c
// tst: my_thing, what it checks, in a line or a few
//  - run: bash bsh/tst.sh my_thing
byte zox_tst_my_thing_ready(ecs* world) {
    // called every frame: return 1 once the world is ready to check
    zox_tst_waiting = "the player's character";     // logged if it times out
    return zox_valid(dbg_player);
}

void zox_tst_my_thing_check(ecs* world) {
    zox_tst_check(1 + 1 == 2, "maths broke, got [%i]", 1 + 1);
}

void zox_tsts_my_module() {
    zox_tst_add("my_thing", zox_tst_my_thing_ready, zox_tst_my_thing_check, 30);
}
```

- **In game by default**: tests start with `--autostart`, straight into a new game.
- **Setups** run once every launch argument is read (`--background` among them), before boot
  (`zox_tst_setup_selected`, from main and module_main): a setup that boots something, i.e. the renderer fixture,
  sees the test's arguments.
- **The renderer fixture** (`src/rendering/tst/fixture.c`): a module build boots no app; an app test that needs only a
  gpu context sets `zox_tst_set_setup(name, zox_tst_renderer_setup_or(NULL), 1)` and runs in its module's own
  rendered build (`verified_modules` in bsh/tst.sh), spawning its own camera, mesh or texture; ui's canvas fixture
  builds on it.
- **Menus**: `zox_tst_set_setup(name, NULL, 1)` runs through the main menu instead (no game).
  Pure logic tests (composing, octrees, mixing) use it too, they're quicker.
- **The void**: `zox_tst_set_setup(name, zox_tst_void_setup, 1)`: the player's character alone, no game or terrain
  (src/controllers/tst/void_player.c). From the main menu a realm of its own (its body parts and items) and the
  player's character far past the menu's scene, kept there by its tags (`DisableGravity`, no `InsideBlock` or
  raycast), its camera on its head in first person, the player set playing; `zox_tst_player_spawn_ready` and
  `zox_tst_player_character` work as in a game. For tests of the body, its poses and what it holds, isolated from
  streaming and physics, and without the terrain's wait: `free_roam_pose`
  (more to move: next.md, Tests).
- **Exits**: `zox_tst_set_exits(name)` passes when the app closes itself (exit buttons).
- **Several programs**: a host and its clients, each on a machine of its own on a private lan, a log each, all have to pass
  ([how they run and how to add one](../modules/networking.md#tests)). `network_lan` is the smallest, `network_pair` a whole game, by hand.

## Patterns

- **Stages**: a test that does several things keeps a stage and its frames, one step per stage
  (`tst resume_no_punch`, `tst quest_dialogue`). Wait a few frames after a change: commands are deferred.
- **Deterministic**: if what you need is random (a quest giver nearby), make it, don't wait for it
  (`tst quest_dialogue` makes an npc a quest giver).
- **The fake mouse**: [src/ui/tst/helpers.c](../../src/ui/tst/helpers.c), `zox_tst_mouse(position, pressed)`,
  `zox_tst_find_click`, `zox_tst_ui_pointer_position`. Press and release on different frames.
  `zox_tst_mouse_taken(position, pressed)` waits until the pointer is there and its button state has been through the
  click systems (this frame and the last), in place of holding the mouse a count of frames.
- **The fake keyboard**: tests read no real keyboard (`zox_keyboard_fake`, on for every `--tst`). Find a key child with
  `keyboard_get_key(world, keyboard, zox_key_w)` and hold or release its `ZeviceButton` with `keyboard_set_key`; the state
  stays until changed (`tst keyboard_events`). Before, SDL overwrote the monolithic keyboard state each frame and tests pushed velocity.
- **Listening**: tests run silent. A test can turn sounds on (`nosounds = 0`) to check sounds spawn, nothing
  plays. To hear one: `--sounds`, to record one: `SDL_AUDIO_DRIVER=disk` (see [audio.md](../modules/audio.md)).
- **What a test reads** comes from the screen's buffer, no file (`zox_tst_screen`, [howto](../howto/tests.md#render-tests)).
- **Files to look at**: write a screenshot with `zox_tst_path("look.png")`: it goes in its module's and
  test's folder, `tst/<module>/<test>/look.png` (a game test's module is its folder in gam/<game>/tst/, as
  `tst/models/editor_playtest/`: `zox_tst_folder`); a name with a folder goes in its module's
  (`zox_tst_path("walk_views/walk.gif")`: `tst/parts/walk_views/walk.gif`), making the folders; its logs beside them, `tst/<folder>/<test>/<test>.log` (failed ones `<test>_failed_<time>.log`);
  never a hardcoded path: the game runs from `bin/<build>/`, tst.sh passes the folder. A screenshot's format is its
  extension: `.bmp` for a tool another script reads back (`zox_load_bmp`; a test reads the screen with `zox_tst_screen`), `.png` to open (graphics/fun/screenshot.c, bmp.c, png.c).
- **A screenshot of a game**: `bash bsh/tool.sh screenshot` (`tst/controllers/screenshot/<flags>_<time>.png`, each run its own),
  `--xr-sim` for the XR simulator's two eyes side by side (a 1440x720 window, each eye square), `--bmp` for a bmp. A
  capture tool, not a visual regression test, so `bash bsh/tst.sh all` leaves it out ([tools](tools.md#screenshots)).
- **Looking at a character**: `bash bsh/tools/body.sh` (your settings, i.e. Block Res 5), then `tst/body_views/body_views.png`: a
  dressed character in the void from 4 viewports (src/parts/tst/body_views.c).
- **A video of any test**: `bash bsh/tst.sh <name> --record` leaves `out/tests/<name>_<date>_<time>.mp4`, the last 10 kept
  (bsh/tests/record.sh). The runner starts and stops it, a test has nothing to do; without the option nothing is recorded.
  60 frames a second (`zox_tst_record_fps=30` for fewer) of the test's own clock: smooth however slow the machine if it steps it
  (`zox_tst_step(1.0 / 60)`), else as fast as it ran. The window's size, `--1080p` for a bigger one. From the test's first
  frame, loading too, or once its fixture's made if it has one. A test with no graphics says so and passes as ever; one
  that makes its own gifs (walk_views, punch_views, lod_flyby) keeps to those. ffmpeg makes the video: not installed,
  tst.sh asks to install it before it starts (bsh/shared/install_lib.sh `zox_require_command`, by the system's package
  manager, winget first on Windows). Without it the recording stays a gif, of 30.
- **A scene of its own**: `zox_tst_set_fixture(name, fixture)`: the app boots with no menu or game, the fixture is called
  each frame till it returns 1, then the test runs (src/parts/tst/handling_views.c, a character in the void).
- **Looking at an animation**: `zox_gif_record(path, fps)` records the screen from the next frame, `zox_gif_stop()`
  finishes it (src/graphics/fun/gif.c, each frame its own 256 colours, held for the real time between frames). i.e.
  `bash bsh/tools/punch.sh`: the punch from 4 angles, `tst/punch_views/punch.gif`, `punch_slow.gif` (2s) and
  `tst/punch_views.png` (its frames in a grid); `zox_tst_gif_fps=30` for more frames (20 by default).
  `bash bsh/tools/walk.sh`: the walk from 4 angles, `tst/walk_views/walk.gif`, crouched `crouch.gif`, and `tst/walk_views.png`.
- **Looking for a flicker**: a screenshot is one frame, and a flash can last one or two. `zox_frames_record(count)`
  records every frame in memory, from the end of the frame it's armed in, so arm it a frame before the change.
  `zox_frames_flash(settled, strayed)` then finds pixels the first and last frames agree on that a frame between
  strays from, whatever their colour; `zox_frames_save(prefix)` writes them as pngs (src/graphics/fun/frames.c). i.e.
  a window opening, where a render camera drew grey onto the screen. A flash that isn't
  white reads as whatever its colour is in the frame: look for change, not a colour.
  `--bones` on any of these draws the bones over the body made see through and painted by bone.
- **Looking at a model**: `bash bsh/tools/model.sh <name>` (iterating a blueprint: edit, run, look at
  `tst/models/<name>.png`, ~45s with the build, ~10s `--nobuild`), or `zox_tst_model=<name> bash bsh/tst.sh model_views`, then `tst/model_views.bmp` (kept per model in `tst/models/<name>.bmp`): a realm
  model from 4 viewports on gray (`spawn_viewport_camera`, `CameraFilter`, see [src/models/tst/model_views.c](../../src/models/tst/model_views.c)).
  `zox_tst_model_variants=1` shows a model group's first 4 variants side by side instead (i.e. `zox_tst_model=chook`).

- **Fixtures by module** (a module build boots only what its module has): `zox_tst_set_setup(name, NULL, 1)` a
  headless test with no app; `zox_tst_renderer_set_app` an app test needing only a gpu context
  (rendering/tst/fixture.c); `zox_tst_ui_set_app` one on a canvas (ui/tst/fixtures.c); `zox_tst_huds_set_app` one on
  the game's menus (huds/tst/fixture.c); `zox_tst_set_full` one only the full game can run, kept in its shards;
  `zox_tst_set_vulkan` one run on vulkan too (`--vulkan-suite`, CI's last engine shard: gpu_restore);
  `zox_tst_air_chunk` one empty chunk, `zox_tst_world_ready` a world with no player, `zox_tst_player_spawn_ready` a
  spawned player (controllers/tst/_.c). `zox_tst_views_only` hides the hud and the menu camera's view for a test's
  own viewports. Pick the lowest that has what the test checks.
- **Chunk lighting**: [src/terrains/voxel/tst/light_helpers.c](../../src/terrains/voxel/tst/light_helpers.c), with the
  room helpers in glow_relight.c: a block's light by channel (`zox_tst_light_at`), a hollow box written as an edit or
  as generation writes (`zox_tst_box_write`), its walls' and inside's light (`zox_tst_box_lights`), a chunk's light
  stage (`zox_tst_chunk_light_stage`), each drawn face with its corner lights, gpu or cpu (`zox_tst_chunk_mesh_faces`),
  and the most light a face may have (`zox_tst_face_light_bound`). Start from the air chunk fixture (air_chunk.c), as
  tst generated_dark does.

## Test the engine, not the content

Engine features get tests; content made from them doesn't. A node graph is content: test each node and the node
systems that run graphs (`model_nodes`, `node_graphs`), not each block's or model's graph built from them. A new block
(a pot plant) is data from tested nodes: look at it with the block viewer (Looking at blocks and models), don't pin
its shape in a test.

Which type a test is, and how each is made and run: [types of tests](../howto/tests.md#types-of-tests).

## Manual tests

A manual test is run by hand while working on what it covers. It passes or fails like any test, but it's too long or too
broad for every run: it goes through many cases to find where something breaks. No suite or CI runs it.

- Make one with `zox_tst_set_manual(name)` after `zox_tst_add`; it's listed as `[tst] manual: <name>`
- Run it by name, `bash bsh/tst.sh <name>` (`--module <module>` builds only its module); a script that runs a few and prints a table goes in `bsh/tests`
- **CI is to take under 10 minutes** (2026-12-25), to fit Codeberg's runners ([devops](devops.md)): a test that takes 10 seconds or more
  is manual, or it stalls every run. Its time is in its log, from `running [<name>]` to `PASSED`; what it covers keeps a short
  test in the suite where one can
- **5 seconds is the warning, 10 the limit** (2026-12-27): `bash bsh/tst.sh all` ends with who's over each, a run's whole time, start to exit
- Nothing random: go through every combination in a fixed order, so a change in its numbers comes from the code
- One test a view or mode (`camera_walk`, `camera_walk_third`, `camera_walk_hitch`), so each runs on its own or side by side
- A new test is always manual first. Once it's proved useful it moves to the automatic ones: take its `zox_tst_set_manual`
  line out, and its row below
- Too long to move as it is, what it finds gets a small test in the regular suite, that one case alone (`camera_walk` found the turn between two
  walls, `tight_gap` keeps it fixed)
- With nothing it checks it's a tool; playing a flow of the game through, it's a game test

| Manual test | Goes through | Checks | Run |
|---|---|---|---|
| `file_whole` | a realm's info saved again as nothing more can be written | it says so and loads as it was last saved, nothing is left beside it | `bash bsh/tst.sh file_whole` |
| `save_unnamed` | a bare tree with a member of a prefab with no name, then one linked to something with no ID | it is not written and says which member and why, put right it is | `bash bsh/tst.sh save_unnamed` |
| `save_tree_bytes` | a tree with fixed IDs and each kind of record, saved, changed twice | its file is the bytes it always was | `bash bsh/tst.sh save_tree_bytes` |
| `trees_numbers` | a tree and a change to it written for a peer in memory, taken away, read back | it comes back as it was, only what's marked for a peer went, a name went once. Cut anywhere or with a wrong number it's refused and leaves nothing | `bash bsh/tst.sh trees_numbers` |
| `sharing_copies` | what a peer was told of a thing with a value of each sort, its links and its changes, said by another peer after it's gone | the copy is as it was, a link finds who it waited for, a member moves from one to the other, a gone thing's number is used again once that's heard and not before. Another's word isn't taken, a copy set here is said | `bash bsh/tst.sh sharing_copies` |
| `sharing_behind` | a peer with too much on its way, then a thing of 3,000 members | it's told nothing more, then all as it is, links to it kept. The thing isn't told, and is once it's smaller | `bash bsh/tst.sh sharing_behind` |
| `sharing_between` | a member goes and comes back as one peer is told whole, another goes as the notes of that are read | both peers have it as it is after, nothing twice or missing | `bash bsh/tst.sh sharing_between` |
| `sharing_near` | a bare land of 12 columns with a thing in each, a peer that walks along it and back, a thing that walks to it, one asking late | it has what's 3 columns away at most, 4 if it had it, to and fro over an edge tells nothing, late or not is the same | `bash bsh/tst.sh sharing_near` |
| `sharing_near_first` | 500 things in each of 4 columns, one peer at the end of them | never more than 8 kB of new ones at once, all of a nearer column before the next | `bash bsh/tst.sh sharing_near_first` |
| `sharing_moves` | a body that walks straight, turns, stops and walks back, how it goes said to one peer and then by another | one packet in 2 seconds on the straight, the copy pushed there, within 0.6 metres and just where it ends, no jump. Who hasn't the thing is told nothing | `bash bsh/tst.sh sharing_moves` |
| `sharing_moves_lost` | the same, a packet that never comes, one after a newer, some after its stop or before the thing, a stop that comes late | it ends where it should each time, and nothing old takes it back | `bash bsh/tst.sh sharing_moves_lost` |
| `sharing_moves_bare` | the same without a body | it's moved there | `bash bsh/tst.sh sharing_moves_bare` |
| `sharing_moves_nowhere` | two things that move, one's place not a number, then past the world's end | nothing is said of that one, and what's said of the other can be read. By hand | `bash bsh/tst.sh sharing_moves_nowhere` |
| `sharing_moves_owner` | a thing and its part with a value marked `OwnerOnly`, and a tag that's marked `Shared` too | its owner keeps them, a copy has none, the tag is told to nobody | `bash bsh/tst.sh sharing_moves_owner` |
| `sharing_broken` | every byte of what's told changed in turn, all of it cut short everywhere, a prefab nobody may use, a place that's nowhere, a text without an end | what can't be read ends that peer and leaves nothing behind | `bash bsh/tst.sh sharing_broken` |
| `link_table` | a list of 300, its 299th asked for three times, then 300 | a place is asked once and alone, none and past the list are no entity's, a longer list begins again | `bash bsh/tst.sh link_table` |
| `flesh_crease` | a chest of a muscle on each side, with no crease, with one, and with one but its muscles of no group | the crease sinks between the two and nowhere else, and only between groups | `bash bsh/tst.sh flesh_crease` |
| `flesh_hang` | two pads by hand the same but for their hang, no body | the one that hangs is thickest under its middle and has less over it, the other is the same both ways | `bash bsh/tst.sh flesh_hang` |
| `model_quality` | views made by hand of a ball, the same with a ridge down it, and outlines of a curve, an S and three of them | the ball is calm, the ridge is a lump and only there, each outline has its own bends | `bash bsh/tst.sh model_quality` |
| `model_arms` | a round arm by hand beside a trunk, hanging, held out, and held out with a cut at its wrist | as thick held out as hanging and as thick as it was made, the cut one is broken there and only that one | `bash bsh/tst.sh model_arms` |
| `flesh_shoulders` | the bones of two people by hand, one with its shoulders back | its shoulder joints are so much further back and its arms with them, its hips and head where they were | `bash bsh/tst.sh flesh_shoulders` |
| `flesh_keep` | a round head with a narrow lump on its front, its skin not settled, settled wide, and settled as wide but keeping its forms, then one with a lump of muscle, not settled and keeping its forms | the wide one wears it thin, the one that keeps is as big as it was, its lump lower, and so is the lump of muscle | `bash bsh/tst.sh flesh_keep` |
| `flesh_hair` | a head whose brow stands out over its flesh, bare and with a fringe | hair is in front of every place of the brow, with no hole, and past a neck it is the head's | `bash bsh/tst.sh flesh_hair` |
| `flesh_part` | a small body, its 17 parts each made alone, and each cut from it | every voxel of the whole is in one part and one only, with its colour and bone, no limb has any before its joint, a cut part is as made alone, and past the edge of its cube there is nothing | `bash bsh/tst.sh flesh_part` |
| `flesh_smooth` | a round head with a lump on its front and its back and a skin that smooths nowhere, then a smooth place on its front, then a skin that wraps | that lump is lower, the one on its back as it was, and the wrap is under neither | `bash bsh/tst.sh flesh_smooth` |
| `flesh_strokes` | a round head by itself, a stroke across its front pressed in, then raised | its front is so much further in or out, its back and what's past the stroke are as they were | `bash bsh/tst.sh flesh_strokes` |
| `realm_blocks_long` | a bare realm of 300 blocks, numbered | the 300th's material, glow and collider are its own, each block has its index up to the 255 a voxel holds and none after | `bash bsh/tst.sh realm_blocks_long` |
| `entity_table` | 150 entities asked for three times, then more than it has places for | each is asked once, none and a deleted one are 0, two on one place are told apart | `bash bsh/tst.sh entity_table` |
| `realm_blocks_long` | a bare realm of 300 blocks, one with no picture and one a liquid | the 300th's material, glow and collider are its own, those with pictures have places in the tilemap up to its 255 and the rest none | `bash bsh/tst.sh realm_blocks_long` |
| `block_deleted` | a bare terrain of one chunk with two blocks, one deleted | it's air there, the one beside it is itself | `bash bsh/tst.sh block_deleted` |
| `quadtree_wide_values` | a root and its four children, by hand, of 1 and 257 | told apart set, reduced, copied and moved | `bash bsh/tst.sh quadtree_wide_values` |
| `edit_wide_values` | a bare chunk, 300 put in a voxel by its edits, then 44 | 300 is there, then 44 over 300: a byte on the way makes the second no edit | `bash bsh/tst.sh edit_wide_values` |
| `chunk_blocks` | two chunks side by side whose lists of blocks differ, a coarse lod, a chunk of 255 kinds asked for one more | a block reads the same in both, across their border and in one grid, coarse is the commonest, a 256th kind is refused, then goes in once another is gone and every other voxel is as it was | `bash bsh/tst.sh chunk_blocks` |
| `chunk_blocks_full` | an edit of a 256th kind, one that takes a kind out, the first again | the first leaves nothing and no system hears of it, the last goes in | `bash bsh/tst.sh chunk_blocks_full` |
| `chunk_blocks_workers` | 16 writers of 20 kinds each on every thread, one chunk and its lock | each voxel is what its writer last put there, while the list grows, fills and is gone through | `bash bsh/tst.sh chunk_blocks_workers --module chunks` |
| `voxel_links` | 64 links in one chunk, edits beside them, its tree gone to one node and opened again, one let go, then a link on all 4096 voxels | each is found at its voxel alone, till it is let go, and a chunk without any has no table | `bash bsh/tst.sh voxel_links` |
| `voxel_links_workers` | 16 writers racing for the first link of 2048 chunks, then linking, finding and letting go in one | no link is lost to a table made twice, each finds its own | `bash bsh/tst.sh voxel_links_workers --module chunks` |
| `block_full_kept` | an item of two blocks placed by hand in a chunk of 255 other kinds, then with one of them gone | the two are kept, no edit is asked and the player is told, then one goes in | `bash bsh/tst.sh block_full_kept` |
| `wide_voxel_faces` | a chunk of block 1, stone, beside a chunk of block 257, water, on a bare realm, each the first in its chunk's list | the stone shows its side to the water and the water none back, each corner has its own block's uvs, light goes through the water: a voxel read past its own list, or a byte in the cpu's grids, makes the water stone | `bash bsh/tst.sh wide_voxel_faces` |
| `wide_voxel_gpu` | the same two chunks meshed by the compute shader | the same faces, uvs and heights, the glow of the water in its vertices, none in the stone's: a voxel read as a byte in the shader makes the water stone | `bash bsh/tst.sh wide_voxel_gpu` |
| `gpu_grid_kinds` | a chunk of every other voxel a block, 16, 17, 256 and 257 kinds with air, one side beside a finer chunk | packed in 4, 8, 8 and 16 bits a cell, all six sides of each block show with its own uvs, the finer side a quarter: a width read wrong names another block | `bash bsh/tst.sh gpu_grid_kinds` |
| `block_models_first` | eight bare models queued, a realm block's asked for last | none of the others is made before the block's | `bash bsh/tst.sh block_models_first` |
| `gpu_meshes_near_first` | ten bare chunks far and four near, all meshed again at once | no far mesh goes to the gpu while a near one waits | `bash bsh/tst.sh gpu_meshes_near_first` |
| `navi_octree` | two bare chunks: flat ground, a wall, a road, a pit, water, a fire, a zone people live in, then edits in each | each place's heat by hand, flat ground a few nodes, and an edit makes again only the chunks that read it | `bash bsh/tst.sh navi_octree` |
| `path_search` | bare octrees made up from little maps, a wall, a hill, a road, a sealed room and open ground, searched at once and a place at a time, and an npc asking | each way goes where its map lets it, by the wall's gap, the hill's step and the road, none into the room, over a chunk with no heat or past the places it's let get to, and an npc has the way it asked for last, over frames | `bash bsh/tst.sh path_search` |
| `npc_path_door` | a bare door in an all air chunk and a bare npc with a way through it, someone else in the doorway behind it, then back with the door open | it goes by each point, is never in the shut door, the door stays open while someone's in it and is shut after, one it found open is left | `bash bsh/tst.sh npc_path_door` |
| `npc_copies` | a bare villager and a monster with a stat, told to a peer, deleted, then said by another | each is of its kind with its name, seed, genes, levels, place and turn, in the realm; it has no brain, nothing under it has an ID, not what it was dressed in after either, it is in no saved tree. A hit does nothing to a copy. Dead there too as it dies, gone as it's caught. One given its genes comes with them, and they change there as they do here. Another of a kind is 80 bytes at most | `bash bsh/tst.sh npc_copies` |
| `npc_copies_walk` | a bare body told of a stroll, a run, a stop, then late, held, and with a height of its own, at 60 and at 10 frames a second | it goes as told within 25 cm by its own move, runs only to run or as it's late, stops just there. Held it's put there from 3 metres. A height of its own is let be | `bash bsh/tst.sh npc_copies_walk` |
| `npc_homes` | a bare town of three houses on made up heat, five villagers, the sun going down a little a frame and up again, one on a smooth terrain | the closest house first, a bed each, one homeless, none in the player's; off home at dusk each in its time, each by its own bed and not sent there twice, out in the morning; not one kept, nor one talked to till that's over, the one on a smooth terrain none | `bash bsh/tst.sh npc_homes` |
| `npc_says` | bare npcs, one off home at dusk, one in a fight, a coward running, one that follows, one waiting for who's in its way | what the npc view says of each names what it does, why and who | `bash bsh/tst.sh npc_says` |
| `npc_wander_heat` | a critter and a monster on a bare chunk of cold, mild and hot strips with 0 round them, a minute and a half of wandering each or longer till the critter has strayed, and a critter on a roof 3 blocks wide | none is ever on a 0 and all walk about, the critter gets to the hot, goes where it's colder only while it strays, never to the cold, and comes back, the monster keeps to the cold and the mild | `bash bsh/tst.sh npc_wander_heat` |
| `npc_zone_heat` | a bare chunk whose npc zone turns on then off, and one it never does | the first has a heat while it's on, the other none | `bash bsh/tst.sh npc_zone_heat` |
| `npc_walks_today`, `npc_walks_round`, `npc_walks_brain` | 200 bare npcs a ground go to a point 12 metres off: nothing between, a post, a wall, a corner, people standing or coming, the same at a doorway, and a doorway off to the side by the search's way. Straight at it, going round, by a brain | today's: all there with nothing between. Round: all there on every ground, none walked into or pushed, none dithers at the doorway off to the side. The brain: all there but in a corner or a doorway, none walked into or pushed. Each logs who got there, how long, touching, pushing, turning | `bash bsh/tst.sh npc_walks_round --release` |
| `npc_walks_learn` | ten brains that know nothing walk 2,000 times each, then the 200 by what they learnt, 4 minutes | they get there with nothing between, in under 12 seconds, logs the rest | `bash bsh/tst.sh npc_walks_learn --release` |
| `npc_walks_costs` | 108 npcs and 1,092 on their way at once, each of the three ways | nothing, logs what each system takes a frame | `bash bsh/tst.sh npc_walks_costs --release` |
| `npc_wanders_cross` | 100 pairs of bare npcs on flat ground, each two wandering to the same spot from any two sides, straight on and then going round | more than half of the pairs touch going straight, none going round | `bash bsh/tst.sh npc_wanders_cross` |
| `npc_wanders_costs` | wanderers with going round and without: 100 and 1,000 about a town, 100 in one chunk, wandering and standing, 100 far apart | nothing, logs what each system takes a frame | `bash bsh/tst.sh npc_wanders_costs --release` |
| `neural_frames` | small, mixed and large brains, up to 10,000, some slow or of one kind, thinking and learning on the program's workers | nothing but that they think, logs time a brain and a link, average and slowest frame, memory, allocations ([stats](../stats/neurals.md)) | `bash bsh/tst.sh neural_frames --release` |
| `body_character_res` | a body of boxes at Block Res 4, then 5, 3 and 4 again | its voxels follow, its size in the world doesn't, and back at 4 it's the body it was | `bash bsh/tst.sh body_character_res` |
| `genes_walk` | bodies of boxes built from genes: each gene at its least and most, three mixed by a seed. Their joints, on bare skeletons | they go through the course of `locomotion`, the limits of `leg_joints` and the shoves of `balance_shoved`: feet reach the ground and stay, it gets as far as asked, a hit leaves it up. The genes are the running game's, one that moves no joint is left out | `bash bsh/tst.sh genes_walk --game zoxel` |
| `head_own` | a person's head's graph, bare, asked for by four characters | near, one with a nose, ears and other eyes has a head of its own, and one with a plain face the same head voxel for voxel. Further off, or without a face, it's the realm's | `bash bsh/tst.sh head_own` |
| `genome_seed` | 200 seeds and a small list of genes | a seed gives the same genes twice, no two seeds the same ones, each in its kind's part and reaching both ends. A gene more in the list changes no other | `bash bsh/tst.sh genome_seed` |
| `genome_born` | three of a bare kind spawned in one merge, two of one seed | each has its genes and all they change with no frame between, two genes in one component too. The two of a seed are alike, the third isn't | `bash bsh/tst.sh genome_born` |
| `genome_given` | one of a kind given its genes, before its seed is set and after, changed, saved and loaded | it has one genome, the last given, and what that changes. A gene its kind got since is its seed's. One with its seed's genes has none to save | `bash bsh/tst.sh genome_given` |
| `body_genome` | two given genes, one with a body | that body alone is asked to be made again | `bash bsh/tst.sh body_genome` |
| `neural_edit_costs` | links and neurons put in and taken out of a running brain and its rate changed, one at a time | that as many are left as before, logs what each costs | `bash bsh/tst.sh neural_edit_costs --release` |
| `neural_pendulum` | a body's centre over its feet, a child's and a grown up's, pushed about with its signals up to 0.2 seconds late: by today's balance rule, by that told how late it is, and by ten brains that learn it from nothing, 2 minutes | that the rule told stands still however late, and the brains learn to catch what one set by hand does up to 0.07 seconds late. Logs the push each catches, how often it loses its footing and how still it stands ([what came of it](../plans/neurals.md#keeping-a-body-upright)) | `bash bsh/tst.sh neural_pendulum --release` |
| `neural_learns_xor` | brains of small neurons and with a cluster, 10 seeds, two senses that only count together | that they learn it, which they don't yet ([todo](../todo/refactors.md#neurals)) | `bash bsh/tst.sh neural_learns_xor` |
| `tile_looks` | a chunk with a hole and another chunk's gap at its edge, then a tile taken from that chunk | each corner has the look its block's rules say, and the edit changes the one beside it | `bash bsh/tst.sh tile_looks` |
| `texture_parts` | a graph of a box, a turned limb and a part not shown, on textures of 16 and 32 | each is where it's written at both sizes | `bash bsh/tst.sh texture_parts` |
| `texture_file` | a texture's file with two flows, then one with a wrong line | its flows and frames by name, a part moved by where its frame is, the same look again the same group, the wrong line refused | `bash bsh/tst.sh texture_file` |
| `texture_joints` | a curve through a joint and one on it, the first with two key poses | the pixels it covers at a flow's start and half through it | `bash bsh/tst.sh texture_joints` |
| `texture_pick` | a colour picked unlike another from one like it and one not, and one picked like another, 8 seeds | never the one like it, unless there is no other; the nearest, half way on to it | `bash bsh/tst.sh texture_pick` |
| `flow_play` | three players of one group: one walking, one still, one asked for a flow there isn't | each is on its own frame, a stride goes by speed and a rate by time, past its end it goes round or stops if it's played once, another flow is from its start and shown at once | `bash bsh/tst.sh flow_play` |
| `character2_flow` | a bare 2D character standing, walking, turning round, leaping, falling and landing, its system run by hand | the flow it plays each time and how far through its air it is, a step down is still a walk, a turn and a landing end, its picture is flipped with its flow | `bash bsh/tst.sh character2_flow` |
| `tile_scenery` | two bare chunks of hand-made ground, one over the other, a realm with one kind | what stands is on its block in the open, goes when roofed over, is back in the same places after, freed with its chunk | `bash bsh/tst.sh tile_scenery` |
| `neural_learns_rates` | choice and memory at four learning rates | nothing but that it runs, logs how many of 10 seeds learn and in how many rewards | `bash bsh/tst.sh neural_learns_rates` |
| `neuron_maths` | one neuron worked out by hand | what it says for each setting | `bash bsh/tst.sh neuron_maths` |
| `cluster_batch` | random clusters and as many small neurons | that both say the same | `bash bsh/tst.sh cluster_batch` |
| `cluster_edits` | links put in and cut in a cluster as it runs, the same done to small neurons | signals, traces and what's owed are the same | `bash bsh/tst.sh cluster_edits` |
| `cluster_kinds` | clusters of one prefab | that they share its wiring and weights, own them once changed, and outlive it | `bash bsh/tst.sh cluster_kinds` |
| `neuron_steered` | a neuron, and a cluster of one, steered each way there is | what they say by hand, and as before once what steered them is gone | `bash bsh/tst.sh neuron_steered` |
| `cluster_attention` | four clusters, a brain that can attend to one | the loudest runs most, the rest hold what they said and get their turn, one that's asked for runs within some frames | `bash bsh/tst.sh cluster_attention` |
| `brain_grows` | brains not wired to what they'd need to hear, 6 seeds, with room to grow and with none | with room most learn it, with none none do, and never more neurons than the room | `bash bsh/tst.sh brain_grows` |
| `brain_prunes` | a brain with weak links of every kind | only those that do nothing go, a grown neuron none hears too | `bash bsh/tst.sh brain_prunes` |
| `brain_window` | a running brain opened from the inspector, then edited in the window by clicks, fields and the menu | a card a neuron, a wire a source, live signals and thickness by weight; paused it stands still and steps; its text at the end is as if edited by hand | `bash bsh/tst.sh brain_window --module editor` |
| `brain_held` | two brains alike, one held a while and let go for some frames | it goes on to the digit as the other, one born meanwhile is silent | `bash bsh/tst.sh brain_held` |
| `brain_paces` | brains that think 15 times a second, and a cluster slower than its brain, beside ones that think every frame | the same thoughts to the digit, a hundred spread over the frames, holds, traces and what a reward teaches near the same | `bash bsh/tst.sh brain_paces` |
| `brain_genome` | two brains of one genome | its weights are the genome's, one learns and the other and the genome stay | `bash bsh/tst.sh brain_genome` |
| `neural_nudged` | random brains that learn, some steered | a link's trace is what nudging its weight does to its action's chance | `bash bsh/tst.sh neural_nudged` |
| `neural_reflex` | brains of zero to some neurons between a sense and the outputs | frames from sensed to acted | `bash bsh/tst.sh neural_reflex` |
| `neural_late_reward` | a reward some frames after the action | it goes to what was lately done, by how long ago | `bash bsh/tst.sh neural_late_reward` |
| `neural_turns` | a reward | frames till the chances change | `bash bsh/tst.sh neural_turns` |
| `neural_learns_choice` | small neurons, and a cluster, a few seeds | an action for each of three things seen is learnt from rewards | `bash bsh/tst.sh neural_learns_choice` |
| `neural_learns_memory` | the same | a cue gone when it's asked for is learnt | `bash bsh/tst.sh neural_learns_memory` |
| `actionbar_window` | a bare canvas narrower than ten frames, a character with ten action slots | the window is ten by one and no wider than the canvas | `bash bsh/tst.sh actionbar_window` |
| `drop_action` | a bare player and character, a stack of three in its picked slot | a tap drops one, held the rest, no other slot touched | `bash bsh/tst.sh drop_action` |
| `drop_thrown` | a bare character over a floor, a drop made by the running game | it is thrown ahead and lies on the floor | `bash bsh/tst.sh drop_thrown` |
| `pickup_dropper` | a dropper, another and a dropper that goes, items dropped by hand | another takes it after the short wait, the dropper after the long one | `bash bsh/tst.sh pickup_dropper` |
| `music_crossfade_game` | a whole game started and ended from the menus | the menu music fades out as the realm's fades in, and back (the rules alone are `music_crossfade`) | `bash bsh/tst.sh music_crossfade_game` |
| `combine_beside` | an arm and a cloth in the same cells, either placed first | none of the arm's voxels are missing; hips and an arm that overlap each keep their middles; no bone shows where they gave way; cloth cut off past an arm goes | `bash bsh/tst.sh combine_beside` |
| `combine_hang` | two pieces of cloth hanging side by side behind a leg in a cloth of its own | each has its own voxels, none of the leg or its cloth is by them, the leg behind has its cloth's colour | `bash bsh/tst.sh combine_hang` |
| `combine_tuck` | shorts two thick round a chest and a leg, a shirt one thick over them | none of the shorts past the shirt, on any side or corner, under it they are whole, and where the shirt is open they show | `bash bsh/tst.sh combine_tuck` |
| `combine_far` | two parts, one placed 300 voxels along a body | its voxels are where it was placed, none 256 short of it | `bash bsh/tst.sh combine_far` |
| `joint_poses` | a body of twelve boxes in trousers and a coat, combined, meshed and weighted, each joint through all it can do, alone then together, 394 poses | no face torn between parts not joined, no corner pulled open, no skin through the cloth, no piece of the coat on a leg or of the body loose | `bash bsh/tst.sh joint_poses` |
| `corner_between` | a corner's 8 voxels: a chest, a shoulder and an arm | it moves with the shoulder alone, whichever's face asks | `bash bsh/tst.sh corner_between` |
| `sea_level_view` | a generated realm's land meshed and drawn, the camera over open water, two shots | the view's middle is mostly water and it moves (the water in the voxels is `sea_level`) | `bash bsh/tst.sh sea_level_view` |
| `find_quest` | a whole game's starting quest: its tracker, panel, a villager outside and inside a town | tracked at the start, its text and panel shown, done only in a town, 3 cookies (the rules alone are `quest_found_town`) | `bash bsh/tst.sh find_quest` |
| `quest_dialogue` | a quest giver talked to four times in a level, its quest slain, handed in, the talk closed two ways | each talk's lines, the quest given once and rewarded once, gaze released, xr heads (the data is `quest_choice`, `quest_collect`, `quest_found_town`) | `bash bsh/tst.sh quest_dialogue` |
| `slime_pounce` | a slime beside the player in battle in a whole level | it squashes, leaps and hurts the player (the squash and leap alone are `skill_pounce`, its hit runs at night) | `bash bsh/tst.sh slime_pounce` |
| `xr_stick_all` | the xr stick walk at 72 and 90 fps, turning, turning still, the wall, knocked, in water | steady top speed, no coasting, the body recentres, the wall, getting up (`xr_stick` has the 72 fps and the wall) | `bash bsh/tst.sh xr_stick_all` |
| `ui_leaks_long` | the options menu opened and closed, nine cycles past the baseline | the canvas entities, gpu buffers and textures match the baseline each time (`ui_leaks` has three) | `bash bsh/tst.sh ui_leaks_long` |
| `vox_size` | a vox model at every depth, 1 to 7 | as big at each, filled to its bounds, no gap under it | `bash bsh/tst.sh vox_size` |
| `trail_stack` | uis of 4 heights over one head, one gone, one resized, then its owner dead | none overlap, in their order, the rest close up; the dead's stay put | `bash bsh/tst.sh trail_stack` |
| `dialogue_choices` | a dialogue's line with two choices, a gamepad on Next | the pad's on the first choice, back on Next once they go | `bash bsh/tst.sh dialogue_choices` |
| `bed_pad` | a player asleep in a bed of a bare terrain, a gamepad | the pad is on Wake, B wakes it | `bash bsh/tst.sh bed_pad` |
| `bed_home` | two players, each asleep in its own bed of a bare terrain | the sleeper's player gets a HomePosition by its bed, the other's none; the second bed leaves the first's alone | `bash bsh/tst.sh bed_home` |
| `bed_lie` | a character asleep in a bed of a bare terrain, no player | asleep it lies on the mattress, awake it stands one block beside the bed, not in one of its blocks | `bash bsh/tst.sh bed_lie` |
| `bones_rebuilt` | a bare skeleton on an owner with a small vox, its voxels changed | the old mesh stays the drawn one until the new one is swapped in | `bash bsh/tst.sh bones_rebuilt` |
| `chest_taken` | a chest's item taken into a saved slot, then one without an ID | the character saves and comes back with it; one it can't name is left out, the rest saved | `bash bsh/tst.sh chest_taken` |
| `burn_death` | a character burnt to death, killed by a hit, by its first, and deleted in its fight | its health bar and other uis fade out, none come after | `bash bsh/tst.sh burn_death` |
| `debuff_stat` | a bare kind with a debuff halving its speed and one on another stat, a character of it, a level, the debuffs off | its speed is the half, the half of the more, then the whole, its stat untouched | `bash bsh/tst.sh debuff_stat` |
| `dyes` | the dyes of 12 themes, and an owner with none | none without a theme, each found by its rarity, each more vivid than the last | `bash bsh/tst.sh dyes` |
| `elder_house` | the walls of 3640 towns, every size and thickness; its largest and smallest built each way | room for one in each, its door to the square, a block a step up to it, a way in to its bed, one sign, never a player's home | `bash bsh/tst.sh elder_house` |
| `shop` | the walls of 3640 towns, every size and thickness; a shop deep and shallow built each way | never in its elder's house, a way in to behind its counter, up to the bed and down to the cellar by its stairs, one sign | `bash bsh/tst.sh shop` |
| `skeleton_run_stop` | a bare skeleton's run slowed to a walk, then to a stop | its head eases back from the run's lean, a first person view on it | `bash bsh/tst.sh skeleton_run_stop` |
| `locomotion` | five bare skeletons (a person, short, long, crouched, four legs) walked, run, stopped and turned through a course, at 60, 30, 15 and 12 frames a second | the foot stood on does not slide, planted ones stay on the ground, steps take turns, it leans with its speed and stands upright | `bash bsh/tst.sh locomotion` |
| `feet_planted` | one bare skeleton standing, its spine leant, shifted slowly sideways, the same without `PlantFeet` | planted feet stay, step one at a time and settle under it; not planted they slide | `bash bsh/tst.sh feet_planted` |
| `loot_roll` | two bare loot groups of three items, 300 seeds, then one item more | nothing at a chance of 0, always at 100, one of many gives one, the same seed the same loot | `bash bsh/tst.sh loot_roll` |
| `item_worth` | bare items, one a rarity, a skill or a stat each | the rarer or the more it does the more it's worth, a coin its level's | `bash bsh/tst.sh item_worth` |
| `shop_stock` | a bare shop, shelf and loot group in an air chunk, 100 seeds | the same wares each time, a bigger town's worth no less, a ware at each place, a sold one's stays empty and its neighbour's doesn't, none outside a shop | `bash bsh/tst.sh shop_stock` |
| `shop_buy` | a bare shop, shelf, coins and buyer in an air chunk | every price is paid to the coin with change, the ware looked at is the one taken, short of coins, out of the shop or dead it's back in its place, paid it's the buyer's, its place empty and the coins' slot told | `bash bsh/tst.sh shop_buy` |
| `loot_nested` | a bare group in a group, and one in itself | the inner one's loot comes, the other ends | `bash bsh/tst.sh loot_nested` |
| `chest_fill` | a bare chest and its kind with loot groups, bare slots filled from one | its own group before its kind's, none with neither, its items in the first slots | `bash bsh/tst.sh chest_fill` |
| `dungeon_chest_loot` | bare chests in a dungeon, beside it and in no tunk, their region generating then done | the dungeon's chest has its group whichever came first, none is left waiting | `bash bsh/tst.sh dungeon_chest_loot` |
| `loot_kill` | two bare kinds, one with a loot group of an item, one of each dead | the first drops the item, the second nothing | `bash bsh/tst.sh loot_kill` |
| `load_chunks_text` | a text with `LoadUIChunks`, its realm's terrain with its count set by hand, another realm's beside it, run twice | it says Chunks [loaded/near] and asks for its draw once, the same counts asks nothing | `bash bsh/tst.sh load_chunks_text` |
| `network_journal` | a room and a net player, a third of all packets lost | a thousand numbered entries, one of 5,000 bytes, come once each, whole and in order, and one the other way | `bash bsh/tst.sh network_journal` |
| `network_loose` | a room and a net player, all that's sent lost as the second of two packets goes | the first comes once and whole, the second never, and where each says the journal was | `bash bsh/tst.sh network_loose` |
| `network_lan` | a host and two clients, three programs on machines of their own | the room found by asking the lan and not on loopback, each sees all the others where they moved | `bash bsh/tst.sh network_lan` |
| `network_lan_chat` | the same three with a log each, then a client sending twenty lines at once as another | what each says is in every log by its name, cleaned of control characters, the flood is cut short and is its sender's | `bash bsh/tst.sh network_lan_chat` |
| `network_lan_sharing` | three machines, the host and client 1 with a thing each, client 2 asking late | all have both as they are and the link between the host's, a client can't change the host's, both go. One who says what can't be read is out | `bash bsh/tst.sh network_lan_sharing` |
| `chat_line` | the menu canvas and a keyboard, a character with a log | T opens the line, what's typed moves nobody, Enter says it and Escape doesn't | `bash bsh/tst.sh chat_line` |
| `network_lan_near` | the same three, client 1 walking away from the host's thing and back, the thing changed meanwhile | it's gone there alone, what's for all isn't, and it comes back as it is | `bash bsh/tst.sh network_lan_near` |
| `network_lan_moves` | the same three, a body on the host that goes 3 metres and stops | both clients' copies go by packets and end where the host's is | `bash bsh/tst.sh network_lan_moves` |
| `network_lan_npcs` | three machines with the same bare land, the clients 12 chunks from the host, npcs in every chunk that takes them | none lives on a client's own. The host stops them all, and each client has every one that's near it, within a centimetre of where it stands | `bash bsh/tst.sh network_lan_npcs` |
| `network_lan_door` | the host and a client with the same bare land, a wall with a door in it put up by the host, a villager before it | the villager opens it and walks through on both, its copy by its own move, and it's shut after. The client breaks its top half and all of it goes on both | `bash bsh/tst.sh network_lan_door` |
| `network_peer_land` | a room in a realm with a terrain, a peer in it | land round it once it's heard of, none before | `bash bsh/tst.sh network_peer_land` |
| `network_lan_players` | the same three, the host's screen split, Tab's action held on each, then a client leaving | a row for each player by name, the one who left off the list, no list out of a room or let go | `bash bsh/tst.sh network_lan_players` |
| `network_lan_vpn` | a host and a client, another network having the way out on both | the room found all the same, each network asked by its own broadcast address | `bash bsh/tst.sh network_lan_vpn` |
| `network_lan_leave` | the same three, a client leaving, then the host | who left is gone for the rest and they still have each other, and the last one hosts the room as the host closes it | `bash bsh/tst.sh network_lan_leave` |
| `network_lan_host_left` | the same three, the host leaving, then joining again | the next in line hosts the same room, the other goes on with it and they see each other move, the first host finds the room there and joins | `bash bsh/tst.sh network_lan_host_left` |
| `network_lan_host_killed` | the same three, the host's program killed | the same by its silence, put back in time | `bash bsh/tst.sh network_lan_host_killed` |
| `network_lan_host_split` | the same three, nobody hearing anybody, then all, then the host heard by nobody | each hosts a room, then all are in the first host's again. The same with two left together | `bash bsh/tst.sh network_lan_host_split` |
| `network_lan_host_npcs` | as `network_lan_npcs`, then the host's program killed | what the next host had copies of are the same things with a brain, no home has two once its chunks have spawned, and the other client has them all where they stand | `bash bsh/tst.sh network_lan_host_npcs` |
| `network_edits_host` | a host and two clients in one program, all apart and each with an edit, then together. Then the host leaves as each client edits a block | all three have each one's from while they were apart. Then both clients have both, and what the host made before | `bash bsh/tst.sh network_edits_host` |
| `network_edits_kept` | a client that takes a room over, its realm with no folder and a realm of its player's own with that seed | a folder of its own with the edits of before and since, there when it's opened again. The same room taken over again goes on in it, and the player's own realm is as it was | `bash bsh/tst.sh network_edits_kept` |
| `network_edits_long` | a host and a client whose realms have the same 300 blocks, the client's in the other order. The host edits one place with all of them. By hand | every edit is of the same block on the client, though one message lists 255 kinds at the most | `bash bsh/tst.sh network_edits_long` |
| `network_not_ready` | a client whose game is loading, its host leaving | it isn't ready till its game plays, and with no realm and nobody to host it's out and joins another room | `bash bsh/tst.sh network_not_ready` |
| `network_lan_host_unready` | three machines, the next in line not ready as the host leaves | the one after hosts, and it goes on with that one | `bash bsh/tst.sh network_lan_host_unready` |
| `character_folder_begun` | a character in a realm without a folder, that gets one | no journal before, one after, and it comes back from it | `bash bsh/tst.sh character_folder_begun` |
| `network_news` | a bare player with a canvas | a toast each time the room's host is another | `bash bsh/tst.sh network_news` |
| `network_keeps_time` | a program minimised alone, in a room of its own, in another's, and out of each | its time goes on in a room and stops alone, however it left. By hand | `bash bsh/tst.sh network_keeps_time` |
| `game_keeps_time` | a bare game paused, then saving, its realm with `KeepsTime` and without, put on and taken off meanwhile | the realm's clock runs with it and stops without. By hand | `bash bsh/tst.sh game_keeps_time` |
| `sharing_taken` | a copy of each of two peers', with something only an owner has on it and its part | one peer's taken: it has that again, no owner, the same thing. The other stays a copy. Given up, only the taken one goes | `bash bsh/tst.sh sharing_taken` |
| `network_lan_voxels` | the same three, an air chunk each | a block each one places is in every terrain | `bash bsh/tst.sh network_lan_voxels` |
| `network_pair` | zoxel twice, one hosts and one joins from the menus, drawn | bodies that follow, a block from each. `network_lan` and the two under it test the same with nothing drawn, so it's in no suite | `bash bsh/tst.sh --game zoxel network_pair` |
| `shine_end` | an icon off and one on, each with a shine block under it | the off icon's block goes, the on icon's stays | `bash bsh/tst.sh shine_end` |
| `icon_overlay_reopen` | a bare window with an overlay child, the overlay off then on, the window hidden and shown between | the off overlay stays unseen by its Alpha, the on one shows and has no Invisible. By hand | `bash bsh/tst.sh icon_overlay_reopen` |
| `zoxball_pose` | a bare ball with a base and a lid, shut and level, then open | the glow fades by the step, the halves' brightness follows it, the lid turns by the lid angle and the base stays | `bash bsh/tst.sh zoxball_pose` |
| `pal_slot_once` | an action bar with two slots of one pal and a third of another, then a plain bar | the slot the pal left is emptied and asked to draw, the others stay, a plain bar is left alone | `bash bsh/tst.sh pal_slot_once` |
| `death_falls` | two bare entities that just died, one with a skeleton | the one with a skeleton keeps its size to fall as it is, the other shrinks away | `bash bsh/tst.sh death_falls` |
| `name_label_level` | a bare npc near a playing camera, its levels still to be raised, then raised | no label before, one after. By hand | `bash bsh/tst.sh name_label_level` |
| `levels_raise_threads` | 2048 characters asked for a raise each frame for 60 frames on the workers, beside the regen of the stat they raise | none of the 122880 raises lost (one in 120000 was before regen stood aside) | `bash bsh/tst.sh levels_raise_threads` |
| `map_position` | a map of one piece over two bare tunks, its player's camera at the first, then the second | the piece is linked to the tunk the camera is at, asked for its texture once, moved on | `bash bsh/tst.sh map_position` |
| `load_lids` | a bare player and camera, the clock's step fixed | loading shuts the lids in the closing time and the label fades in, after it they open and the load lets go | `bash bsh/tst.sh load_lids` |
| `load_lids_frames` | the same in the pipeline | the lids shut in the frames the closing time asks for, so the system runs once a frame | `bash bsh/tst.sh load_lids_frames` |
| `data_mouse_corner` | a canvas of a player on a gamepad, then on the mouse, with the held icon | off the mouse it is in the top right corner with no device link, on it follows the mouse | `bash bsh/tst.sh data_mouse_corner` |
| `pal_guard` | an owner, its summoned pal and a foe in a fight with the owner | the pal takes the foe and fights, a coward does not, no foe left it leaves the fight | `bash bsh/tst.sh pal_guard` |
| `flecs_tag_reads` | 4096 blocks of numbers changed in place every fourth frame by some workers, read by others | read by its tag none is half written, how many are as they're written logged | `bash bsh/tst.sh flecs_tag_reads` |
| `node_lines_read` | a graph file written by hand, its kinds the test's own bare ones | its nodes in order with their label, values, defaults and the end added | `bash bsh/tst.sh node_lines_read` |
| `node_lines_refused` | eleven files with a wrong line each | none loads, and the wrong line's number is known | `bash bsh/tst.sh node_lines_refused` |
| `node_lines_many` | a node of 40 inputs, its last one written | the last is what's written, the first its default | `bash bsh/tst.sh node_lines_many` |
| `node_lines_written` | the read graph written again | the same text, no defaults in it | `bash bsh/tst.sh node_lines_written` |
| `flecs_system_all` | six bare entities in three tables, a system that spawns a batch of what it gathered | one call goes through them all, the batch is there in that call with its values | `bash bsh/tst.sh flecs_system_all` |
| `particle_batch` | 40 emitters in tables of their own, every other one cubes, a rate of 0, one below, one emitter deleted | each lets out its rate, of its prefab, in its bounds, with its values | `bash bsh/tst.sh particle_batch` |
| `particle_batch_ends` | a batch of 25 on fixed frames, their emitter deleted | all there till their life is over, then none | `bash bsh/tst.sh particle_batch_ends` |
| `particle_seeds` | one seed twice, another, the next frame's, two emitters in tables of their own | the same seed is the same particles, the others aren't | `bash bsh/tst.sh particle_seeds` |
| `array_threads` | the same with 512 arrays resized each time, so their memory moves | the same | `bash bsh/tst.sh array_threads` |
| `flecs_shared_adds` | 4096 entities on every worker adding to one value of another entity, and to their own | none of their own lost, how many of the shared logged (one in seven) | `bash bsh/tst.sh flecs_shared_adds` |
| `turn_about` | a vector turned about an axis, the angle back, a number wrapped | `float3_turn_about`, `float3_angle_about` and `float_wrap` agree | `bash bsh/tst.sh turn_about` |
| `locomotion_shoved` | the same shoved, thrown up, limp, near to far and back, a foot on a step, one with no legs | the feet let go and held as they should, back on the ground under it after | `bash bsh/tst.sh locomotion_shoved` |
| `hang_pushed` | a tail of three bones behind a leg under hips, still, the leg swung back into it, then carried ahead. One ahead of a leg lifted with its knee bent | it hangs as it was made, is pushed clear of the leg, comes back, trails. The one ahead lies along the thigh, no higher | `bash bsh/tst.sh hang_pushed` |
| `leg_signs` | two legs and four, their body's middle between them or off to a side | each swings against the one beside it and the one behind it | `bash bsh/tst.sh leg_signs` |
| `tentacle_trail` | a tentacle of five bones under a body carried along, then stopped, at 10, 30 and 60 fps | hangs down still, trails as far behind at each, comes to rest | `bash bsh/tst.sh tentacle_trail` |
| `float_height` | one that floats over flat ground, then shoved, at 10, 30 and 60 fps | round its height by its beats and never still, knocked off and back | `bash bsh/tst.sh float_height` |
| `outline_steps` | a small block of one colour, its Outlines at 0, 1 and 2 | its edges as they were, one darker shade added once, the black | `bash bsh/tst.sh outline_steps` |
| `ui_scale_kept` | the menus, their UI Scale set to half and back | the mouse, what it holds and the tooltip are at it too, though made once | `bash bsh/tst.sh ui_scale_kept` |
| `coop_pause_one` | two players on one screen, both playing | one shared canvas however many times it's spawned, both players linked to it, none left when it's gone | `bash bsh/tst.sh coop_pause_one` |
| `held_rotation` | a held item's turn, by itself | its up is along the thumb and its front along the fingers | `bash bsh/tst.sh held_rotation` |
| `quest_tracker_back` | a tracker made with no quest, one given, a picture over all the canvas at layer 0 | its back is as big as its words, and seen over the picture | `bash bsh/tst.sh quest_tracker_back` |
| `healthbar_once` | a bare character into battle three times with no leaving between, then out | it has one health bar, the first, then none | `bash bsh/tst.sh healthbar_once` |
| `healthbar_bounds` | 24 fighters in and out of fights, their health up and down, for 320 frames | no part of a health bar is placed or as wide as past its canvas | `bash bsh/tst.sh healthbar_bounds` |
| `transform3_scale_nearest` | a character with a Scale3, a canvas of its own Scale1 over it, a bar and a letter with none, then the kinds the other way round | the bar and the letter are placed by the canvas's scale | `bash bsh/tst.sh transform3_scale_nearest` |
| `statbar_bounds` | a bare stat over its most, with no most yet, under 0 | its bar is full, empty, empty | `bash bsh/tst.sh statbar_bounds` |
| `maths_obb_touching` | turned boxes apart, touching and overlapping | the points they touch at, the way out and how far | `bash bsh/tst.sh maths_obb_touching --module maths` |
| `crowd_apart` | two that stand in each other, one walked into, light and heavy, one dropped on a head, a dead one, 30 to 90 fps | apart softly, the light one further, then still; the dead one left be | `bash bsh/tst.sh crowd_apart --module physics` |
| `crowd_way` | two walk at each other in a way one of them wide, 30 to 90 fps | both get past without shaking, a player never walked back | `bash bsh/tst.sh crowd_way --module physics` |
| `loose_bodies` | loose boxes dropped, stacked, walked into, light to too heavy | they lie still, stay stacked, go by their mass, none inside another | `bash bsh/tst.sh loose_bodies --module physics` |
| `loose_grips` | a loose box held, dragged and let go as it moves | the grip holds no harder than its strength, pulls back as much, keeps its speed let go | `bash bsh/tst.sh loose_grips --module physics` |
| `handling_reach` | a bare body's hands to things at many heights and sides | they touch it, under half a second, not through it | `bash bsh/tst.sh handling_reach --module bones` |
| `handling_hold` | boxes of several sizes and weights picked up, walked, turned, knocked and let go | the palms stay on, it comes back after the knock, it keeps its speed let go | `bash bsh/tst.sh handling_hold --module bones` |
| `handling_push` | boxes from light to too heavy, pushed then dragged | the heavier the less it goes, too heavy stays and stops the body too, never inside it | `bash bsh/tst.sh handling_push --module bones` |
| `handling_brace` | a bare body shoved at a wall or a crate, with arms and without | its hands hold it up better than the wall alone, never through it, off again once steady | `bash bsh/tst.sh handling_brace --module bones` |
| `handling_limbs` | six bodies with 0, 1, 2 and 4 arms, four legs, no legs | each holds with what it has and stays up | `bash bsh/tst.sh handling_limbs --module bones` |
| `handling_world` | a villager on bricks, shoved at a brick wall, then given a crate | its hands on the wall's face, the crate carried and put down | `bash bsh/tst.sh handling_world` (`--record` to watch) |
| `capsule_carry` | a capsule body by a pebble, a boulder and a heavy box on flat ground | the first two picked up, carried and put down, the heavy one stays; the quick one to run while working on it | `bash bsh/tst.sh capsule_carry --module bones` |
| `rock_shape` | rocks of 30 seeds | they fill their box, are closed, the same each time | `bash bsh/tst.sh rock_shape` |
| `tree_shape` | trees of 60 seeds, every kind, some far off their usual proportions | up to their height and out to their crown, closed, the same each time | `bash bsh/tst.sh tree_shape` |
| `handling_views` | a whole character carries a crate, then pushes a heavy one | held off the floor, carried, back on it, the heavy one moved | `bash bsh/tst.sh handling_views` (`--record` to watch) |
| `balance_shoved` | six bare bodies (short, long, crouched, four legs, none) hit, hit twice, pushed and shoved hard, from 8 sides or 4, slow frames too | a hit makes them stumble, a hard shove fall, all steady and upright after, no pose jumps | `bash bsh/tst.sh balance_shoved` |
| `balance_steady` | five bare bodies walked, run, stopped and turned, one looking at a point, at 60, 30 and 15 frames a second | never off balance by their own move, the head level, its look on its target through a hit | `bash bsh/tst.sh balance_steady` |
| `balance_held` | a bare body into a wall, pinned as it gets up, killed and gone far as it lies, seen from, put somewhere else as it stumbles | it stops or stumbles, tries again, is let go, never falls seen from | `bash bsh/tst.sh balance_held` |
| `balance_rises` | a bare body knocked onto its back, front and side, one with long legs, one without arms, at 60 and 30 frames a second | up in 1 to 2.6 seconds, its hands and a knee held it before its feet did, its hips under 2 metres a second, no limb in the ground | `bash bsh/tst.sh balance_rises` |
| `stand_grip` | two bare bodies on their own feet shoved alike, one on ice | the ice's feet slip and it goes further, the stone's hold to a centimetre | `bash bsh/tst.sh stand_grip` |
| `stand_rates` | one nudged at 60, 30 and 15 frames a second | as far off and as quick at each | `bash bsh/tst.sh stand_rates` |
| `stand_view` | one stood a minute, then shoved | the place a view is at stays, then goes to where it stands next and not back | `bash bsh/tst.sh stand_view` |
| `balance_fall` | a villager on a brick floor, hit, then shoved hard | it stumbles, then falls, lies on the floor and gets up with its movement back | `bash bsh/tst.sh balance_fall` |
| `fall_view` | the level's first person player shoved off its feet | its view goes over and back up with it, no snap, never in the ground, as it was after | `bash bsh/tst.sh fall_view` |
| `camera_walk` `camera_walk_third` `camera_walk_hitch` (a 50ms frame every 37th) | standing and 8 directions, by walking, running, jumping, crouching and punching, by looking left, ahead and right, among bumps and walls, over chunks' edges | the view never snaps, a first person one never jumps on its body | `bash bsh/tests/camera_walk.sh [60 240]` (frames a second): both, a table and every frame in a csv |
| `shot_spares_blocks` | two shots on two blocks, one's skill sparing them | that block stands, the other breaks | `bash bsh/tst.sh shot_spares_blocks` |
| `laser_hit` | a laser used once, one ahead of it, one past its range and one behind | the one ahead is hurt, the others not | `bash bsh/tst.sh laser_hit` |
| `bone_round_eyes` | two bones, the eyes in one's box, then out of it | the one they are in is drawn with no size, the other whole | `bash bsh/tst.sh bone_round_eyes` |
| `mesh_clones_moved` | a bare mesh with a clone, swapped for another mesh | the clone is the new one's, with its vertices | `bash bsh/tst.sh mesh_clones_moved` |
| `player_respawn_bare` | a bare player playing, its character alive then dead | it plays on, then its respawn begins, marked as changed | `bash bsh/tst.sh player_respawn_bare` |
| `realm_paused` | a bare game and realm, a body on its terrain's clock, played, paused and resumed | its time stands still only while paused | `bash bsh/tst.sh realm_paused` |
| `instance_lod_again` | 256 instances, the depth of each set again as its last is linked, by every worker | each draws its model at the last depth set. It needs `--module`, the open program has one thread | `bash bsh/tst.sh instance_lod_again --module rendering` |
| `round_lean` | a round box of a block graph that leans, and a wide band of one | it goes over its box with its lean, its corners cut, its ends square to it and as thick all over | `bash bsh/tst.sh round_lean` |
| `graph_in_graph` | a model graph of files, one inside another | its voxels and colours are those of one file with all their lines, a value on the line is set in it, and one that leads back to itself is refused | `bash bsh/tst.sh graph_in_graph` |
| `turret_joints` | a turret's bare parts on a floor, a wall and a ceiling, stepped by hand | onto points all round, never over its motor nor past a limit, back after a knock ([turrets.md](../modules/turrets.md#tests)) | `bash bsh/tst.sh turret_joints` |
| `turret_place` | a turret placed on the 6 sides of a block, one dug | it lies on the side aimed at, its parts with it | `bash bsh/tst.sh turret_place` |
| `turret_sight` | a placed turret and two foes, seven cases | which one it aims at | `bash bsh/tst.sh turret_sight` |
| `turret_shoots` | a placed turret with a model for its shots and a monster with health | its shot is that model with its front along its way, the monster dies, the turret has the xp, its own block unhurt | `bash bsh/tst.sh turret_shoots` |
| `turret_keeps` | a turret with xp, its chunk's file, its block in again | its level, xp and side are as they were | `bash bsh/tst.sh turret_keeps` |
| `player_streamer` | a player with no camera placed, walked, its character gone, then given a camera | the land loads round them, then round the camera | `bash bsh/tst.sh player_streamer` |
| `stream_end_unseen` | solid land with no mesh, a camera on it, then none | it's waited for with the camera, loaded without | `bash bsh/tst.sh stream_end_unseen` |
| `time_fast` | the program run in long steps for a second, then ended early | frames of 0.1s at most, a clock with them, usual again after | `bash bsh/tst.sh time_fast --module timing` |
| `senses_who` | eleven pairs, ahead, behind, past a wall, far, in the dark, running | who's seen and who's heard | `bash bsh/tst.sh senses_who --module senses` |
| `sensed_lost` | one seen nearer, out of sight, gone, then long ago | where it was last is kept, then forgotten | `bash bsh/tst.sh sensed_lost --module senses` |
| `portal_layered` | a portal on a wall, a camera moving round it at the middle of the world, 500 and 2000 metres out | none of the wall shows through | `bash bsh/tst.sh portal_layered --module portals` (`--vulkan`) |
| `ui3_layered` | the same with a 3D ui half a centimetre off, as a sign's words are | none of the wall shows through | `bash bsh/tst.sh ui3_layered --unity` (`--vulkan`) |
| `xr_portals` | a pair seen in the simulator's two eyes, turned, aside, far out, in each other, See Through Portals off and on | each eye's picture is what it'd see there, not the other's | `bash bsh/tst.sh xr_portals --unity` (`--vulkan`, `--multiview`) |
| `xr_portal_walk` | a headset's body through a portal by the stick, a lean in and back, a drop into a floor's | the eyes come out where they went in, turned with it, at the same speed, the lids open | `bash bsh/tst.sh xr_portal_walk --unity` |
| `portal_dispose` | portals seen, then destroyed, shut, their terrain or camera gone, See Through Portals off | textures and buffers back to what they were | `bash bsh/tst.sh portal_dispose --module portals` |
| `player_game_saves` `player_game_saves_npcs` `player_save_lost` `journal_failed` `split_screen` `exit_game` `end_game_cleanup` | whole games: saved and continued, a journal that can't be written, two players, a game left, four begun and ended | what was saved comes back, the screens split, nothing left behind | `bash bsh/tests/game_flows.sh`, before a push |

## Game tests

A game test plays the game as a player would: a whole game, input, a flow through several modules (right click an
npc, talk it through). They're slow and broad, so they're kept out of `bash bsh/tst.sh all` and pre release runs:

- `zox_tst_set_game(name)` after `zox_tst_add` makes one; it's listed as `[tst] game: <name>`, not `[tst] test:`
- a capture with no check is a tool, not a test: `zox_tst_set_tool(name)`, `[tst] tool: <name>`, in no suite, run
  by name (bsh/tool.sh, doc/howto/tests.md)
- non-gameplay tests suppress the app's start-scene vox before boot, so it cannot contaminate visual comparisons; game
  tests and ordinary startup keep it. The decision uses stable test metadata, not the transient test-name string
- `bash bsh/game_tests/run.sh` runs them all, `run.sh list` lists them, `run.sh <name> [tst.sh options]` runs one
- the logic under each keeps its own small tests in the regular suite (a game test finds a bug, a small test pins it)
- examples: `npc_talk` and the procedural `stream_seams_world` soak; the broader `lakes`,
  `menu_flow`, `npcs_after_load`, `navigator_inventory`, `coop_navigator` and
  `coop_respawn_navigator` scenarios; `run.sh list` is the current list

## When you fix a bug

Add a test that would have caught it, small: when the bug is in one function, call it on data set by hand
([howto/tests.md](../howto/tests.md)). Then **check it does**: put the bug back, run the test, see it fail.
(`tst node_graphs` fails with the old exclusive `NodeLink`.)

## The tests

| Area | Tests |
|---|---|
| Lints (scripts, no game) | `lint_systems`: system names, signatures, timers (bsh/lint/systems.sh) `lint_maps`: the maps tool on dumps made by hand (bsh/lint/maps.c) `lint_style`: no new raw `ecs_` calls outside src/_ and no new globals outside tests, no new system on the main thread that neither creates nor draws, no voxel kept in a byte (bsh/lint/style.sh, what is there today allowed by its count a file) `lint_links`: no exclusive link unlinked then linked in one go (bsh/lint/links.sh) `lint_deps`: no new loop of modules that use each other (bsh/lint/deps.sh) |
| Core | `hashmaps` `arrayd` `arrayd_moves` `queue_moves` (allocated components through ecs table moves) `links_api` `links_cleanup` `flecs_wildcard_remove` (a flecs bug worked round, fails once flecs fixes it) `flecs_link_pages` (what a link takes doesn't grow with the world) `children` `node_graphs` `spawn_queue` |
| Maths | `maths_vectors` `maths_quaternions` |
| Neurals | `neuron_flow` (a signal goes one neuron a frame, a new one enters each) `neuron_edits` (neurons and links added, cut and deleted as it runs, the rest undisturbed) `neuron_workers` (they think and learn the same on every worker as on one thread) `brain_text` (a brain written as text and read back is the same one, a wrong line refused) |
| Physics | `physics_steps` `physics_long_frame` (30-second frames, paused drift, capped transition and fixed-Hz resume) `physics2_motion` `physics2_rotation` `physics3_motion` `physics3_rotation` `physics3_gravity` `physics3_rolling_gravity` `terrain_collisions` `terrain_ledges` (each also `_10fps` `_30fps`), gravity turned: `terrain_collisions_up` `_x` `_z` `terrain_ledges_x`, `terrain_recording` (a script of bodies compared bit for bit with a recording from before a change), collision costs: `perf_shapes` `perf_voxel_bodies` and the others in [physics.md](../modules/physics.md) |
| Octrees and chunks | `octree_*` `chunk_positions` `chunk_io` `block_gone` `block_shifts` `chunk_file_cut` `chunk_edits_file` `chunk_sides` `vox_mesh_grid` `pipeline_syncs` `tilemap` |
| Block damage | `block_break_damage` (manual health and lethal cleanup) `block_break_dispatch` (two manual chunks, both seam directions, interior and corner edits, first gpu dispatch) `block_break_streaming` (direct neighbour unload/return around an edit) `block_break_streaming_world` (the procedural 64-break loop, a game test) `block_health` `block_damage_elsewhere` (in a realm another machine runs only a player's hits break blocks) `block_crack_textured` `block_smash` `smash_chips` (a smashed block's chips are cubes of its voxels' size, place, turn, colour and light) |
| Furniture | `furniture_place` `furniture_fillers` `furniture_rotation` `block_vox_hits` `block_data_queue` `block_datas_io` `doors` (open, close, swing, pass through, saved) `door_save` (a shut room in the void, saved and loaded, dark) `door_glow` (a glow stone at the far end of a shut hall in the void, past the sun's reach: the door opened lets the sun in, shut the glow alone lights it) `block_activate` (a right click uses a block) `chest_mask` `chest_lid` |
| Terrain | `biome_heights` `biome_map` `region_place` `region_place_prior` `region_zones` `home_roofs` `vegetation_trees` `vegetation_cover` `vegetation_chunks` `vegetation_across` `tree_blocks` `oil_flow` (oil a liquid of its own) `dungeons_spawn` `dungeon_layouts` `dungeon_chunks` `dungeon_chunk_states` `dungeon_monsters` ([dungeons](../modules/dungeons.md)) `cave_carve` `cave_worms` `cave_mouths` ([caves](../modules/caves.md)) |
| Textures | `texture_noise` `texture_outline` `texture_crack` `texture_water` `texture_graybox` `texture_voronoi` `texture_bmp` |
| Lights | `glow_light` (a fixed-seed manual chunk fixture: a sealed tunnel dark before its glow stone, light falling off beside it, dark after removal, every sample settled) `smooth_lights` `lod_lights` (coarse surface-air sampling, in-chunk and cross-chunk, against the whole-cell antithesis) `block_vox_lights` `block_vox_light_sampling` `door_light` (light through a door only open) `door_sky` (a door's light kept as a hole is dug and covered) `glow_view` (a BlockGlow block drawn past white, cpu and gpu meshes) `glow_views` (a glow stone in a brick room) `lamp_views` (a street lamp's glowing glass in a stone cave), clamp, bloom and tonemaps: bsh/tools/view_glow.sh [--lamp] |
| Backends | `bash bsh/tools/compare_backends.sh [--soft] [tests]`: each screenshot test on opengl and vulkan (real gpu), a markdown table of how much they differ and how noisy each is, results in [metrics.md](../stats/metrics.md) |
| Vulkan | `vulkan_clear` (frames clear, read back, carry on after a read back; no validation errors) `vulkan_shaders` (every program's uniforms inside its reflected blocks) `vulkan_skipped_frames` (with nothing to draw to, uploads are done and what they replaced is freed) `vulkan_compute_room` (a frame says it has room for one more mesh till half its rings are used, and the other half still takes one: by hand: `bash bsh/tst.sh vulkan_compute_room --vulkan --unity`) `vulkan_busy_uploads` (a buffer written while it's read takes memory for what's written, by hand: `bash bsh/tst.sh vulkan_busy_uploads --vulkan --unity`) `gpu_mesh_minimal` (one voxel, one upward face, exact vertex positions; `--vulkan` on host or adb) ([Vulkan rollout](../features/vulkan.md)) |
| Rendering | `vox_instance_overlap` (pure shared detector: distinct, quantised, deliberate duplicate, triple and unsorted mixed positions; vode_overlap uses the same helper) `post_processing_toggle` `post_processing_toggle_raw` (the Video setting switches the same live camera between its screen texture and direct drawing, then back, starting with post on and off; the screen read before, after and restored) `coop_skybox` (two manual direct-screen cameras, one skybox drawn round each, no game or players) `particle_mesh` (40 cubes, quads, points and 2D quads are a draw each; a cube's width, fade and brightness) `instance_views` (model_views drawn instanced, the vox instance shader) `gpu_restore` `gpu_restore_game` `gpu_links` (gpu objects let go of and made again, live counts) `lines_spawn` `lines_render` `vox_instance_render` `terrain_render` `cube_gpu_gone` (a cube made while the gpu is gone is there and drawn once it's back, a textured one too: by hand: `bash bsh/tst.sh cube_gpu_gone --vulkan --unity`) `gpu_mesh_frame_full` (4000 models to mesh in one frame, more than its rings hold: all have their mesh some frames on: by hand: `bash bsh/tst.sh gpu_mesh_frame_full --vulkan --unity`) `mesh_colors_wait` (a remesh waiting on its lights keeps its old colors on the gpu) `block_vox_light_sampling` `block_vox_lights` `model_views` `body_views` `punch_views` `walk_views` `outline_views` (camera outlines on then off: lines round models, a see through slime's ring, the background untouched, the setting unsupported only where it can't run: doc/features/outlines.md) |
| Models | `wfc` (wave function collapse: patches, seeds, rules) `block_motif` (each bold pattern read back: solid, on every side, its shape, its second and third colours) `furniture_surfaces` (each material on a box: no voxel comes or goes, 2 shades or more, only its own colour's, the same from its seed) `model_nodes` (fill, box, paint, sprinkle on voxels) `model_shapes` (the shape nodes on graphs of its own: an ellipsoid, cylinder, cone and box filled, lobes without a pinch, a head's neck and eyes, the cookie's chips and crumbs; one piece, mirrored) |
| Cameras | `xr_stick` (manual floor and wall, fixed frame times; the complete two-legged body, eyes and view scale settle before the first speed sample) `xr_frustum` (288 fixed eye corners through the production angle union, projection and planes) `camera_viewports` `camera_projection` `camera_orthographic` `camera_look_at` `camera_viewport_spawn` `camera_downscale` `camera_frustum` `camera_filter` `eyelids` `hdr_target` `hdr_bloom` `hdr_viewport_bloom` (bloom through a viewport camera's screen texture) `grading_setting` `grading_views` `grading_views_alpha` (manual: the Colour Grading setting on cameras, a camera's grade through the rgb and rgba passes) `pixelation_setting` `pixelation_views` `pixelation_views_alpha` `effects_saved` (manual: the same for Pixelation, and both as a player saved them over the game's default) `hdr_output` `hdr_output_switch` (hdr10 output's pq encode, `--vulkan`) `hdr_output_screen` (greyed and off on an sdr screen, `--vulkan --visible --hdr`) |
| Sound and music | `sound_mixer` `sound_formats` `sound_instruments` `sound_balance` `voice_sounds` `hit_sounds` `hit_sound_links` `music_*` |
| Body and gear | `body_set` (a small body cut into its 17 parts, each with voxels and an icon, and put together again on a bare character) `body_full` (a body exactly as tall as there is room for keeps its legs) `npc_skeletons` `skeleton_reach` `arm_guard` (an arm hangs and swings, up only as it's used, eased down) `punch_motion` (a bare skeleton's guard, pulled back elbow, reach and fist at the hit) `bone_pose` (a near body's bone turns to its pose, not past it) `sword_off` (a sword taken off the back stays where it's put, one given is worn; two of a kind take two slots) `free_roam_pose` (the pose kept while the camera roams) `dialogue_aim` (the view at a speaker's head's middle) |
| Text and ui | `navigation_begin` (automatic first selection and a newly opened window superseding an old valid target) `navigation_spatial` (exact neighbours in irregular layouts and across windows) `text_data` `text_order` `font_glyphs` `font_fill` `font_glyphs_fill` `texture_lines` `mouse_click` `ui_leaks` `tooltips` `options_toggle` `options_disabled` (a greyed setting: its toggle not clicked, its slider not dragged or stepped by a gamepad) `scroll_wheel` `list_order` `ui_layout` `exit_menu` `exit_game` `options_tabs` (the options menu's tabs, a window of tabs) `all_items` (the all items cheat gives every realm item) |
| Game | `character_home_save` (bed respawn round-trip and legacy save prefix) `character_model_seed` `block_seed` `raycast_stability` `npc_far_hidden` `load_games` `player_spawn` `continue_game` `end_game_cleanup` `game_saving` (leaving writes its journals first: a file that can't be written keeps the game saving, past its time it says why and stays, cancel gives it back) `saving_screen` (its screens: Cancel while it saves, once failed why with Back and Leave, run with --game menu) `stream_npcs` `npc_attack_void` `npc_attacks` `body_drops` (a death drops a body part rarely, not the whole body) `villager_guard` (a villager fights a slime it sees) `slime_tentacle_wall` (a wall stops a tentacle) `population` `region_population` `npc_leash` `footsteps` `parts` `item_split` `resume_no_punch` `view_hits` (a punch hits the same block in first and third person, no crosshair in third) `walk_bob` (the head bobs once a step, smoothly, the first person view a third of it) `auto_jump` (walking into a step jumps onto it) `jump_tap` (the jump key held at 240 frames a second, tapped, tapped just before it lands) `jump_uneven` (a hitch as it jumps: as high) `doorway` `tight_gap` (turned in a doorway, a body stays on its floor and turns to fit a little a frame) `step_gap` (jumps up a step into a gap 2 blocks tall, a house's door) `split_screen_game` (coop joined on the menu, a new game in the whole world at Block Res 5: the players' bones alike) `gravity_cube` (a gravity cube's field, bodies flipped) `gravity_cube_model` (its blueprint: seeded, windows, neon) `gravity_flip` (a character flipped onto a ceiling: upside down, its heading kept, jumps down) `gravity_cube_vode` (a placed cube plays its frames, its on ones once on) `editor` `walk_view` (running and walking over blocks holds the first person view) `player_camera` (a body in the void: third person starts behind it, S backs towards a still camera, first person is back at its eyes) `touch_play` `touch_punch` (a tapped punch holds the view, its button clear of the jump one) `icon_tooltip` (an item icon's tooltip: how many, or the slot its gear goes in) `touch_actions` (fake-touch tooltip/frame selection, hold particles and pickup, held icon/quantity, cleanup and tap placement) |
| Local coop | `coop_streamers` (terrain lods from the closest player's streamer) `coop_skybox` (a skybox round each camera) `coop_homes` (players spawn at their own homes in one town) `coop_continue` (a saved coop game, each loads at its own position) `coop_gamepad_reconnect` (a gamepad unplugged and back in, its player gets it) `coop_join_continue` (a new second player in a loaded game, in the first one's town) `coop_map_markers` (the other player on the minimap, on its edge when far) |
| Quests | `quest_tracking` `quest_dialogue` |
| Networking | `network_ip_endpoints` (byte4, sockaddr and endpoint text) `network_udp_loopback` (a net player's connect makes the room a connection for its endpoint) `network_udp_queue_drain` (a message then connects, from two players in one frame: every datagram drained, a connection each) `network_room_reconnect` (connecting twice keeps one connection) `network_room_rebind` (a deleted room's port opens again) `network_reliable_resend` (a reliable packet to nobody resent till a room acks it) `network_packet_filter` (a reliable packet queued once, unknown and broken ones never) `network_discover` (a browsing net player lists a host's room once) `network_room_join` (two joins: peer ids, the realm seed, each hears of the other) `network_transform_relay` (a transform relayed to the other peer, no echo, stale and broken ones dropped) `network_peer_leave` (a peer leaving is gone from the room and the others) `network_body_follow` (a peer's body steered to its position, turned, put there when far, on the ground as its peer says) `network_menu_rooms` (Multiplayer lists a room, its footer's Host picks how) `network_join_game` (a room's row joined: its realm loads, the character streams to the room) `network_host_game` (a hosted game's room, a client's body in it, the pause label) `network_edits` (block edits: a host's reach its client, a client's applied and echoed, one joining is sent them all) `network_edits_saved` (a realm saved and opened again has them, for one who joins too), rooms and players from their prefabs on loopback, see [networking.md](../modules/networking.md) |
| Streaming | `terrain_delete` / `terrain_delete_large` (three active-spawn deletion cycles; run the large case with `--stress` so the runner doesn't add `--tiny`) `place_mesh_top` `no_lods` (the setting refines and restores a stationary loaded column, including block-vox depth; new tunks start at their requested LOD) `stream_unload` (land the stream leaves is unloaded a little a frame, kept if the streamer comes back first, the same frame too) `vode_fade_out` (a block vox streamed out fades out, turns back loaded again mid fade, goes at once with its chunk deleted) `stream_seams` (27 manual chunks, exact border counts, LODs on all axes, staged replacement, edits and liquid; actual cpu or gpu meshes against an independent oracle on transition and settled frames) `stream_seams_world` (the procedural streaming soak, a game test) `chunk_mesh_flicker` (the procedural walking soak, a game test: no chunk blank, half-built gpu mesh, new seam, dark/early face flash or never-lit swap; upward-surface and mixed-geometry brightness means logged separately) `lod_light_flash` (27 manual chunks, adjacent refines, unload/replacement and coarsening: drawn-face flashes, early light bakes, never-lit chunks and the swap's neighbour-light wait) `lod_light_flash_world` (the far-16 procedural walk, a game test; 17906 flashes before its fix, 0 after) `lod_flyby` (a camera flying the terrain, recorded, its frames' blinks and light pops: `bash bsh/tools/flyby.sh`, unfinished, todo) |
| Performance | `perf_voxel_nodes` (the least things done to a chunk's voxels: one read at full detail and coarser, a grid filled, the first edit in an even 4 x 4 x 4 and one beside it, a plant's entity put at its voxel, found by it, and all of them gone over) `perf_realm_blocks` (what a chunk costs in a realm of 210 blocks and of 255: its materials, mesh, smooth lights, flood and a model's light, average and slowest) `perf_gpu_mesh` (a mesh made on the graphics card, 8, 16 and 32 voxels a side: what sending it costs the cpu, and from there to its faces read back; `ZOX_VK_STAGING=1` as a separate card) `perf_navi_octree` (a chunk's heat for npcs, hilly and flat, in realms of 5, 210 and 255 blocks: microseconds and bytes) `perf_path_search` (a way 90 blocks off over open ground and hills, and one there isn't: places, microseconds a frame) `perf_particle_emit` (1 to 10000 particles a frame, from one emitter and from a hundred) `perf_terrain` (terrain alone, no player, npcs, hud or particles: its load, 8 seconds idle, 6 stream steps,
each phase's frames; the cleanest numbers for terrain and meshing, `tst/perf_terrain.bmp` its view) `perf_place` (a block placed in a chunk just walked into, and again: its slowest frame, its systems but rendering, the meshes it rebuilds; doc/engine/experiments.md) `perf_idle` (idle rendering: frames a second standing still once streaming settles, either backend; was `render_fps`, numbers in [metrics.md](../stats/metrics.md)) `perf_stream` (stream remeshing: how long each chunk step takes to settle, the frames while it streams; reading
both: "Reading the perf numbers" below) `perf_fly` `perf_stream_game` (the whole game on a fixed seed, walked then flown along a set path through a town at a fixed dt: stream steps (wall seconds from a tunk crossing till its chunks settle at their lod, unsettled if the next crossing comes first) median, p95 and unsettled count, chunks a second, frame ms median, p95 and slowest, hitches over 33ms) `perf_vode_edits` (block voxes placed, spawned, removed, deleted: each phase's median and spread over rounds) `perf_block_health` (256 blocks hit, hit again, broken: each phase's median and spread over rounds) `perf_turrets` (10, 100 and 500 turrets, foes moving about them: each of their systems) `mass_spawn` `mass_delete` `physics2_perf` `physics3_perf` |

Perf tests: `zox_tst_set_perf(name)` marks one (`[tst] perf: <name>`), `zox_tst_perf("what", value, "ms")` logs each
headline number (`[tst] [perf] <test> <what> [<value>] <unit>`, lower is better). `bash bsh/tests/perf.sh` runs them all and
prints each number against its last, `--save` adds that as a section for the commit to doc/stats/perf.md (newest first,
committed with the change it measures, so git keeps the history; >10% flagged). `bash bsh/tests/perf.sh perf_wfc` runs one.

Stress tests check a load far past a game's holds ([perf and stress](../howto/tests.md#perf-and-stress)): `vode_edits_stress` (six chunks, 4608 block
voxes a round), `block_health_stress` (four chunks, 1024 blocks hit, broken and healed a round: no health doubled, no link left) and
`vox_instances_stress` (1000 to 16000 instances). `bash bsh/tst.sh stress` runs them with no report, each alone at far 10
(a size passed wins).

Perf runs: compare on the same land and machine state. `zox_tst_seed=666` gives new games a fixed seed (random land
swung perf_fly 319 to 851 frames), `--stress --far 8` the far distance played with, `--gpu` the real gpu (stop Moss first,
it shares it), e.g. `zox_tst_seed=666 bash bsh/tst.sh perf_fly --gpu --stress --far 8`. perf_fly logs the queue, its
slots by kind and the near lod latency (doc/features/streaming.md).

### Reading the perf numbers (perf_idle, perf_stream)

Scale changes the numbers: a tiny world has none of the far lods that are most of the terrain. Run alone, the
streaming perf tests (tst.sh's `perf_tests`) run at far 8; in a full run (`all`) they're tiny, a smoke run. Each logs
its scale first (`<test> scale [opengl] far [8] vertical [3] meshing [cpu] build [debug]`), marked when it's small;
compare numbers of the same scale and build only. For the game's full distance: `--far 16 --release`. `perf_meshing`
doesn't stream: its numbers are the same at any scale (doc/stats/results.md, Meshing speed).

`perf_terrain` logs the same block three times, `perf_terrain load`, `perf_terrain idle` and `perf_terrain stream`,
with the load's settle time and the steps' (a world with only terrain in it: use it for terrain and meshing numbers,
the others for the whole game). Both others log one block from `src/terrains/voxel/tst/frames.c`, labelled with what was measured (backend, far, vertical, cpu or
gpu meshing). `perf_idle` measures 8 seconds standing still once streaming settles (idle rendering), `perf_stream`
every frame from its first chunk step to its last settling (stream remeshing):

```
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: steps [6] settle in seconds average [0.267] fastest [0.242] slowest [0.300]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frames [162] in [1.60s]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: fps average [101.2] 1% low [53.3]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frame ms fastest [4.12] median [9.62] average [9.88] 99th [18.08] slowest [18.75]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frames over 16.7ms (under 60fps) [5], over 33.3ms (under 30fps) [0]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: slowest thread [9.51ms] a frame, the average one [1.63ms] of [16]; mostly thread [0] (main), in [100%] of frames
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: main thread [4.57ms] its own systems, [4.94ms] multi threaded ones (an even share is [1.35ms])
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: ms a frame by thread, main first: 9.51 2.06 1.72 1.54 ...
perf_stream module [lights3] main thread [3.10ms] a frame, mostly [chunk_mesh_transition_system] [1.20ms]; every thread [12.44ms]
```

- `steps` (perf_stream only): the player moves a chunk at a time; a step settles when streaming moved, and no chunk is
  generating, building sides or meshes, or swapping lods. Lower is better.
- `frames`, seconds: how many frames were measured, over how long (more frames, steadier numbers).
- `fps average`: frames / seconds. `1% low`: the slowest 1% of frames' average, as fps (what stutter feels like).
- `frame ms`: fastest, median (the usual frame), average, 99th percentile (1 frame in 100 is slower), slowest (the
  worst spike).
- frames over 8.3ms (120 fps, the target: steady frames, VR), 11.1ms and 13.9ms (90 and 72 fps, headsets), 16.7ms
  and 33.3ms (60 and 30 fps).
- `slowest thread`: the busiest thread's time in systems, a frame can't be shorter; far over the average one's, the others wait for it.
  `main thread` splits its time: its own systems (uploads, drawing) and its part of the multi threaded ones, beside what an even share
  would be. Merges are in neither. Perf numbers too (`thread_slowest`, `thread_average`; micro test `thread_spans`).
- `module`: the main thread's time in its systems, the longest first, with its slowest system: the main thread is the slowest one, so
  this is what the frame waits for. Every thread's time beside it: a big one shared out well costs a frame little. A system run inside another (a camera's drawing) is counted in its own module only.
- the test's own time is left out (`zox_tst_frames_exclude`): perf_stream and perf_terrain walk every chunk each frame
  to see if streaming settled, ~13ms a frame at far 32, which was counted as the game's before 2026-11-21.
- profiled (perf_stream, perf_terrain's stream, `--profile`): a system's time is its longest run on one thread (its
  biggest piece of work), the frame's systems time the union of their spans (`zox_sys_on_begin` to `zox_sys_on_end`,
  test builds), an average frame split into systems, merges, observers and the rest, each slow frame's largest gap
  between systems (a big merge shows there), and systems with no span (their time is only flecs' estimate).
- `perf_idle` also logs the chunk meshes and vox instances a frame draws, and fails if standing still dirties any chunk
  mesh. This separates redundant rebuilds from the cost of drawing the settled geometry.

For numbers to compare: a release build on the real gpu, the same seed and land, nothing else running:
`zox_tst_seed=666 bash bsh/tst.sh perf_idle --release --gpu --nouis --stress --far 8 [--vulkan] [--gpu_meshing]`
(`--far 32 --vertical 4` for a big world). Results go in [metrics.md](../stats/metrics.md).

The full list with descriptions: the comment at the top of each test, or `bash bsh/tst.sh list`.

## Looking at blocks and models
- A model or block model: `bash bsh/tools/model.sh <name>` (tst model_views, 4 views on gray) -> tst/models/<name>.png
- An animated block (water): `bash bsh/tst.sh block_frames` -> tst/blocks/<block>_frames.bmp, its frames in a row,
  its first tiled 2 x 2 (seams) and its last then first (the loop); checks they change, loop and tile
- Water in the world: `bash bsh/tst.sh sea_level` -> tst/sea.bmp and sea_later.bmp, looking down at open water
- Chunks without terrain: zox_tst_chunk3_parent_ready (src/lights/tst/chunk3_parent.c) makes a realm, then a chunk
  parent of its own with 3 x 3 x 3 all air chunks, lit (the top layer under the sky); edit them with their
  VoxelNodeQueue, find blocks by what they are (zox_tst_chunks_block: material, light). For lights, meshes and edits
  in and between chunks: no streaming to wait on (tst water_light, chunk_uvs). It returns 0 again while an edit
  meshes and lights, so a test edits then waits on it, not on a time
- The world without a player: zox_tst_world_ready (src/controllers/tst/world_only.c) makes a realm and terrain on
  the main menu (register the test with zox_tst_set_setup(name, NULL, 1)); nothing streams until the test adds a
  streamer: spawn_streamer, or a camera (spawn_viewport_camera, prefab_add_streamer, StreamLink to the terrain),
  with StreamerLevel 1 (0 streams regions and towns only); for a picture, nohud and the menu view's Invisible
  (tst sea_level: one camera; tst two_streamers: two streamers, the terrain streams round each)

### Isolated module tests

Build a standalone executable with `bash bsh/build.sh --module collections`.
It imports Core and the selected module's dependency closure into a Flecs world, dependencies before consumers.
Module builds and their test runner are currently headless. App and render scenarios remain in the full game host until
their isolated fixtures are ready. Running a module executable directly advances the world one frame and exits. The core,
engine and prerequisite modules through Tunks are enrolled in CI.

```bash
bash bsh/tst.sh list --module _
bash bsh/tst.sh maths_noise_seed --module maths
bash bsh/tst.sh octree_components --module collections
bash bsh/tst.sh all --module transforms
```

The list and `all --module` suite include tests owned by the selected module and its source-owned internal namespaces,
not tests repeated from its dependencies. Each module has its own test binary, so `--nobuild` reuses the selected
module's build. Module builds link `res` beside the executable for file-fixture tests. The parallel runner prints every
shard's ordinary per-test log and fails if discovered and completed counts differ. A module with no registered tests fails
by default rather than reporting a false green; `zox_tst_allow_empty=1` explicitly permits an empty suite. CI sets that
allowance for dynamically enrolled compile-only modules.

By name with no `--module`, `bash bsh/tst.sh <name>` runs a module-owned test (one its module's suite runs, as CI does:
headless, or app in an opted-in module) in its module build: it lists the full app's registry, finds the test's module
and runs it as `<name> --module <module>`. Their fixtures assume a module build (a realm with no seed, a camera with no
raycast origin), the full app's observers crash on them. `--unity` runs it in the full (unified) app instead, a fallback.
Other tests (game, tools, perf, app tests of modules not opted in) run in the full app as before.

Tests that need the full app or a render fixture call `zox_tst_set_app(name)` after registration. Game tests are app
tests automatically. The module runner always discovers its owned headless tests. A module whose complete isolated app suite
has passed is opted in through `verified_modules` in `bsh/tst.sh` (currently `dialogues` and `sounds`). If the registry discovers app
tests in an opted-in module, the runner adds one SDL/OpenGL binary (`--vulkan` selects Vulkan) and includes those tests
automatically; no test-name list is maintained. Other modules stay headless and their app tests remain in the full host.
The full-binary shards exclude module-owned headless tests and app tests owned by opted-in modules.
See [Module tests](../todo/modularity.md#module-tests) for outstanding fixtures. When app-only sources would add higher-layer dependencies,
guard their includes and registration with `#ifndef zox_module_universe`; the source validator follows the same exclusion.
Keep pure tests in the unguarded portion instead of excluding a whole mixed file. Do not let an app-only test wait for a
fixture that an isolated executable never spawns. Pure tests need no marker. `zox_tst_ui_fixture_setup` proved a minimal
SDL app, mouse, UI camera, canvas and file-manager fixture with `hold_animation`. A large integration-only residue is a signal
to reduce incidental module dependencies, not a target to hide by filtering tests out of module runs.

CI builds and runs each enrolled module on Linux. Their results join the main report as `<module>/<test>`, with missing
module suites reported alongside missing shards. Dependencies are inferred from source and validated in generated module
order; there is no dependency allow-list to edit. CI's matrix comes from `bash bsh/devops/module_deps.sh --list`, so new
modules enroll automatically. Generate the human-readable dependency list with `bash bsh/devops/module_deps_doc.sh`; it
writes [stats/dependencies.md](../stats/dependencies.md).

Run `bash bsh/build.sh --module <name>` to see violations locally. Diagnostics
identify the consumer, provider, source file, line and symbol or include. Fix a
manual cross-module `extern` by using the provider's public interface. For a
cycle, move the shared definition to a lower module or remove the reverse
reference. The source scan covers module C files and hand-written headers,
including tests. Component fields use their owning Flecs namespace (for example `sounds.Sound`), as
[Architecture](architecture.md#component-names-carry-their-module) describes. The isolated compile and link also check
the active build configuration. Modules awaiting enrollment still use inferred dependencies.
