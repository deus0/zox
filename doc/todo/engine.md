# Engine
Networking, platforms, devops, tests, tools: features to do, by module. The near queue is in [next.md](next.md).

## Local Coop
- The second camera only in game, for the second player (and its inputs)

## Networking
What it should be: [design](../design/networking.md). Rooms on the lan, how they work: [modules/networking.md](../modules/networking.md), done so far:
[plans/networking.md](../plans/networking.md). In order, towards playing a whole game together. Each in the net/ sub
module of the module that owns it, with a test of several programs (network_lan) where it crosses machines.
- Sharing like saving (2026-12-29): a thing and its components are marked shared and the engine does the rest, [plans/net_sync.md](../plans/net_sync.md). A step at a time, each looked over before the next
	1. done: the journal's way there, and chat on it ([done.md](done.md))
	2. done: saves' tree writer and reader in core, opened up to write for a peer too ([trees.md](../engine/trees.md))
	3. done: a tree comes, changes and goes, with its children and links ([sharing.md](../modules/sharing.md))
	4. done: only to who is near ([sharing.md](../modules/sharing.md#whos-near))
	5. done: a place in a small packet, sent when the copy would guess it wrong, and copies without what makes them run ([sharing.md](../modules/sharing.md#what-moves))
	6. done: npcs from the host, walking there by their own move ([npcs.md](../modules/npcs.md#in-a-room)). Left of it:
		- a pal called out isn't seen by the others, till step 9
		- a copy that goes is gone at once, where an npc fades
		- talking to a copy doesn't stop the npc on its host
		- fewer copies counted as moving than npcs did on the host once, 42 of 53. Not so on 2026-12-30, 29 of both with 36 npcs: look again if a town of 70 shows it
		- the links that wait found by what they wait for, once joining needs it
	7. done: block edits and doors, kept in files of their own ([saves.md](../modules/saves.md#edits-files)). Left of it:
		- a sign's words, what a turret has learned and the wares in a shop change without an edit: others don't see it
		- who placed a block isn't carried, as a player's number is another's on another machine: with step 9, by an identity that's the same on each. A peer's turret has no owner here
		- a block gone from the realm is air for the host, by its chunk's file, and still the land's own for one who joins
		- places 4,096 chunks apart have one key (int3_hashmap.c): the second's edits hide the first's, an error says so
	8. done: the host drops and another takes over ([networking.md](../modules/networking.md#when-the-host-drops)). Left of it:
		- the other clients' copies go and come again from the new host, faded in. They could stay
		- npcs killed before come back, as their chunk spawns them again on the new host
		- a room's news is a toast, not a line in the log
	9. players' transforms, then 10. the realm's time and items lying about, then 11. health and hits
- The block table's hash in the welcome: a client with other blocks doesn't join. Edits of those it hasn't are left out now
- Leaving: the host told who joined and left
- Peers' bodies: their names over them, fading in and out
- Peers' poses by their ghosts (2026-12-29), not their bones: a player's head and hands are sent, or on a screen where they look and the action they
  began, with what they hold and where they stand. Each machine's own copy of the body follows its ghost by its muscles, as the player's own does
  (after current.md 0.3 item 13)
	- between two packets, and when one is lost, the ghost carries on at its speed as it does for the muscles' lateness, further by the packet's age
	- two machines' bodies won't fall the same way: where a body stands, that it fell and what a hit did are the host's, the limbs each machine's own
- The realm's time and weather from the host (ClockTime), so day and night match
- Several hosts, and players owning parts of the simulation: later, its design in [networking.md](../design/networking.md#larger-worlds-later)
- Npcs from the host: spawned, moved and removed by it near any player, streamed to clients (who spawn none)
- Combat through the host: hits on npcs and players sent to it, health and deaths back, respawns
- Items through the host: drops and pickups decided by it (one player gets a drop), crafting and inventories stay
  each player's
- Skills and projectiles: their casts sent, their effects shown on every machine
- A client's character saved: where it was and what it carried in the host's realm (on the client, by the room's id,
  or on the host)
- A player joining a game in play: sent its npcs, drops and time, not just its edits
- Low priority, friends play together for now (2026-12-29): checks against cheating, edits in reach, blocks that exist, a rate limit
- Rooms past the lan: join by an address, a relay or hole punching, room passwords, a player limit
	- a server of our own for it, later (2026-12-29), its address in the game's data and never in the engine's code. Oracle's free one gives an arm machine
	  of 2 cores and 12 GB and 10 TB out a month, and may take back one that sits idle for a week, so a build for arm linux without graphics
- Two players of a split screen in a room: the second is sent to nobody, and what it says comes under the first's name
- `--splitscreen` with no gamepad ignores scripted input, so a test of two players needs one
- A room lets in more than the 32 it handles
- Bandwidth: transforms quantized and only when changed, only what's near each player (interest), batched packets
- Tests: a packet loss flag (drop a share of datagrams, reliable packets still arrive), three processes

## Args
Design and examples are in [Engine arguments and terminal commands](../engine/args.md).
- Finish the terminal HUD: a vertical scroll area and scrollbar for its logs, long output wrapped in the log's view. Its keys and the wheel scroll it
- After the keyboard input refactor: the terminal test drives the physical key binding and checks gameplay input is
  captured and looked up across realm changes (`terminal_args` covers app ownership, help, reply isolation,
  scrollback, Fog validation, rendering and persistence; `options_tabs` the migrated Options link)

## Devops
- Github actions: more targets in .github/workflows/build.yml (see doc/engine/devops.md): web, and a versioned
  release when a v* tag is pushed
- nightly without a rebuild: the latest master run where every job passed, its artifacts released (it builds
  everything again now)
- monthly backups, automatic, later (2027-01-01): the two hosts are the long term copy, a dated copy a month kept beside them. To decide: where
  it is kept (not on the one PC), how many months stay
- the pages repo mirrored on GitHub (deus0.github.io, GitHub pages), a backup if one forge dies:
	- each copy updates from its own forge's releases (play/ from its nightly, tests/ from its results), so neither
	  needs the other; Codeberg's tests/ comes from GitHub's results until Codeberg runs its own tests
	- one source for the page itself (index.html), pushed to both as zoxel is
	- the readme's badges point at one of them, switched if it goes
- Codeberg on its own, github's copies gone (.forgejo/workflows/build.yml), one step at a time, each job there kept within
  its runners' ~10 minutes and proved steady before the next:
	- first its runs faster: see that its caches are kept (lib, else SDL is compiled every run), time each step
	  (apt, libs, flecs, the build), a prebuilt image with deps.sh's packages, no apt-get each run
	- vulkan only there (2026-12-26). The phone's and the quest's apks are built on the side, unsigned: once steady, the signing
	  key in codeberg's secrets (ANDROID_KEYSTORE, ANDROID_KEYSTORE_PASSWORD, as github's) and into the nightly, then the copy
	  step goes
	- the engine's tests there (4 shards, 2026-12-25) steady over a few runs, then its builds wait for them as github's, and its
	  results make its own tests release
	- linux arm is cross compiled there and never run: try it on an arm machine
	- flecs, SDL and the image from somewhere besides github when it can't be reached (.gitmodules, libs-download.sh)
- we should put zoxel.bin in a sub folder with the right lib files
- Fix x86 on arm builds
	- add ext/mesa compile to libs-compile.sh
		- builds libEGL.so and libGLESv2.so
	- link lib/mesa to linux-x64 in build.sh
    	- don't package Mesa runtime libraries
- Fix android on arm builds
- Remove the mandatory arguments on ./bsh/android/build.sh
- Make sure to tag docker libs properly as release
- Fresh checkouts (worktrees) build fast (2026-12-21, zoxai's doc/BENCH.md "A fresh worktree's first build": 301s
  to 35s once ext/ and lib/ were linked, SDL3 had been built from source each time): headers.sh runs twice in a
  build after a scripted task's own call (10s each: skip it when nothing changed), and 1-3 generated units miss
  ccache every build (~20s: a temp path or time in them?)

## Engine
- [ ] [vulkan] slabs keep the memory a loading world needed for a moment (src/graphics/vulkan/fun/slabs.c never gives a block back): a block wholly free given back once
  the world has loaded. Little is left of it since a busy buffer's new memory is as big as what's written. A room of two zoxels, release, 1280x720, flat after loading
  (2026-12-30):

	| | own memory, before | spare in slabs, before | own memory now | spare now |
	|---|---|---|---|---|
	| meshes in host visible memory, host | 1812 MB | 941 MB | 963 MB | 50 MB |
	| the same, joiner | 1839 MB | 946 MB | 943 MB | 59 MB |
	| meshes staged (`ZOX_VK_STAGING=1`), host | 2332 MB | 1464 MB | 988 MB | 115 MB |
	| the same, joiner | 1999 MB | 1138 MB | 967 MB | 120 MB |
- [ ] [vulkan] a window back from being minimised makes every model's mesh again (GpuRestore), measured in release on Linux with other work on the PC (2026-12-30): its first four frames
  take 0.6 to 2.5 seconds together, the longest 0.3 to 1.2, then 25 to 120 ms each. Seven thousand models of a room are still coming in after 60 frames, about 25 a frame by the
  budget there is (2 ms, `zox_vox_gpu_budget_ms`), the nearest not first. To look at: what the first and the fourth frame wait on, and nearest first
- [ ] [rendering] `spawn_material` and `spawn_material_from_ids` (rendering/pre/material.c) want the gpu at once, so one made while it's gone isn't. Only the debug's render texture cubes use them
- Dynamic modules ([plan](../plans/dynamic_modules.md)): hot swap games in the editor (a shared library it loads; flecs can't unregister components, a swap
	may restart the world), add and remove modules with an editor ui

## Platforms
- A glut build: glut spawns the window, every sdl call we use wrapped for it
- [ ] Saves of an older version, a plan before the Steam release (2026-12-30). Till then a format changes freely and an old world may lose what it had: it's alpha. The plan says what
  a save says of its own version, which changes are carried over and how, what a player is told when one can't be, and a test with a save of each version kept
- Steam release pipeline (`src/platforms/steam`), for the upcoming launch:
  - Build Linux and Windows Steam releases against the Steamworks SDK; fetch the SDK from an authorised private source,
    not the public repository, and compile with the Steam integration enabled
  - Add the Steam app/depot IDs and authenticated SteamPipe credentials as GitHub secrets; add SteamPipe builder scripts
    for the platform depots and check the generated config without logging secrets
  - Add a tag-gated/manual GitHub Action that builds the Steam packages, runs the normal release tests, then uploads the
    matching Linux/Windows depots through SteamPipe; publishing to the live branch remains a deliberate launch step
  - Verify through the Steam client on both platforms: boot and clean exit, user authentication, achievement unlock and
    cloud read/write; then finish the store-page, review, branch and launch checklist

## Tests
- CI: build the debug test binary once and upload it with its runtime files; all eight shards download that artifact
  and run with `--nobuild`, instead of each spending a minute or two compiling the same binary
- Small fixtures still needed for game soaks that were moved without a matching refactor (these are follow-up coverage,
  not completed optimizations):
  - `highways`: deterministic town/region links from every gate, without procedural region selection
  - `lakes`: lake bowls and water levels from hand-built height maps, without a generated world
  - `town_furniture`: generated home furniture placement rules and variants (not just multi-block geometry)
  - `menu_flow`: the complete menu lifecycle without starting and ending two full realms
  - `npcs_after_load`: loaded npc spawn zones and their characters, without streaming a distant wild area
  - `navigator_inventory`, `coop_navigator`, `coop_respawn_navigator`: the shared navigator, tooltip and respawn checks
    with direct canvases, including the second viewport, without a full game
  - `continue_game`: save/continue state without a complete game startup
  - `coop_pause`: two-player pause/resume state without a full realm
  - `split_screen_huds`: two direct canvases and their cameras, without a complete coop game
  - `touch_play`: touch-driven action selection and movement without a full realm
  - `xr_navigator`: the simulated XR navigator and viewport, without a full game
- Core allocated-component stress: extend arrayd_moves and queue_moves with more component combinations, payload
  sizes and table shapes, measuring Flecs' retained tables apart from leaked payloads. Allocation regression tests
  stay in core, not spawning high module game objects to measure them
- Character lifecycle: spawn a few characters, wait for BodyDirty to end and their skeleton meshes to be ready,
  delete them and check their descendants and gpu objects are cleaned up. No heap threshold: the core move tests
  own allocation regressions, this one the character hierarchy's lifecycle
- Streaming between chunks, reusable to measure its speed
- Wave function collapse
- Spawning a humanoid npc
- Items: a world item spawned to pick up, and the picked up item checked
- Dialogue text: each new letter's scale animated 0, 1.2, 1 over 3 frames; the glitchy first letter (likely its
  spawn) gone
- More ui tests, tabs too (simple and reusable)
- Models: every realm model spawned, in a grid; the model test swaps to a variant every 5 seconds to show them; a
  simple test spawning a vox mesh alone (by an entity reference); a mesh viewer ui from a chunk's data
- Characters: every kind spawned in a grid
- Editor tests: the ui shows the data as it updates
- A stress test with 100k terrain chunks, to try fewer states: a byte component (even one generate state in core)
  instead of event tags added and removed. The tags fragment tables (each new table runs ~380 observers, 20k to 40k
  moves a flight) but they let systems skip idle chunks entirely; a byte means every system checks 100k idle
  chunks every frame, so idle frame time may go up. Measure both at the high end (idle frame time with 100k chunks
  loaded, and flying) before changing anything (2026-11-15; numbers so far in refactors.md, Optimizations)
- Flecs tables in game: a test of their total (fewer tables, faster queries), in the src tst module over the engine
- Pipeline sync points checked
- Binary size: tst binary_size logs it, a budget by zox_tst_binary_mb (logs only till a number is picked)
	- needs: a budget decided; check the release build (bsh/build.sh, no --debug) carries no test code
	- try to reduce it, proposing bigger changes first
- Node and model tests
- `--nohud` for screenshot tests (the hud hidden), and a clear sky view (the player lifted, its body hidden: the
  camera in its head sees its hat looking up); then add tst sky_clouds (written, not added)
- Lights settle: after a block changes, its light finishes spreading within a few frames
- tst model_variants: one model from 16 realm seeds, screenshotted in a 4x4 grid of viewports, so similar objects
  can be made to vary more (every realm should feel unique)
	- like tst model_views (src/models/tst/model_views.c): realms generated one after another, a copy of the model's
	  mesh from each, a camera per cell filtered to its copy (CameraFilter, CameraRenderer), gray, --1080p
	- checks every cell drew, logs a variety score (pairs of cells that look different), fails if most look the same
	- bash bsh/variants.sh <name> -> tst/variants/<name>.png, like bsh/tools/model.sh
- Spawning a terrain chunk, as a test function
- Animated text
- Numbers that impress for readme.md: a test measuring the engine's capacity
- `bash bsh/tests/test.sh <name>`: finds the test in the modules' tst folders, compiles that file with zoxel's src and
  flecs, outputs a test to run
- 2D rendering tests

## Gizmos, Debug and Tools
- Graphs that reload in realtime (2026-12-31): a graph's file saved and what it made is made again in the open game, no restart: a level and its
  builds ([levels.md](../modules/levels.md), [builder.md](../modules/builder.md)), blocks, items and textures after. Whoever is in it stays where they
  are, and a file with a mistake in it keeps what's there and logs the line. Game code reloading is [dynamic_modules.md](../plans/dynamic_modules.md), windows its step 8
- [ ] a graph in another is one way for every module (2026-12-31): a texture's names a graph and runs its steps (src/nodes/fun/sub.c), a model's names a file, takes values for what's in it and
  has a copy of its own (src/nodes/io/lines.c). The values are what textures lack, the names what models lack
- Voxelize polygon models (2026-12-31): a tool that makes a mesh (`.obj`) into voxels at a depth, written as a `.vox` (`write_vox`, src/models/io/write.c)
	- first Eve's reference, kept in the project to compare her with later. It's CC BY 4.0 (David Onizaki), so its credit is kept beside it and in the credits, and it isn't in the
	  game itself
	- then a density check, ours against it at the same depth: how full each slice and each part is, where one has voxels and the other has none
	- later for bringing in other models
- `--export` as an .obj for Blender, its uvs and colours too, when it is needed ([export](../howto/export.md))
- A skeletons gizmo in the "gizmos" ui: toggle the bones, their transparency, a face view to debug the meshes; F6
  toggles the bone debugs
- A mode showing block ids in item tooltips
- Gizmos: towns, houses, player respawn points, regions (their bounds, a big X through each)
- Chunk debugging:
	- an X drawn in a chunk once its mesh builds
	- lines at a chunk as things happen to it (a ChunkBeamDebugger entity): its voxels updated, its lights, its
	  render depth
	- a chunk visualization in gizmos (replacing the removed `ChunkDebugger`): the selected chunk's bounds and
	  position, NodeDepth, RenderDepth, ActiveDepth and its generation, lod, light and mesh state; its six neighbour
	  links and border faces coloured for missing, extra or internal and mixed lod faces; reusing the editor's
	  selection and gizmo drawing, debug only and cheap when off, with a screenshot fixture
	- select it: press F while aiming at a chunk to open a chunk ui with all its info (its verts, states), with a
	  close button
- Hotkeys made easy: zox_on_key_pressed(key_z, test_thingo)
- Delete all saves, from the test window
- Click a SoundData to play it
- Profiler: exact frames; the max system time as a red graph over the regular one; plot lines at a set value, scaled
  to the frame's max, several curves (frame time behind, system time in front)
- Terrain depth in the debug options
- A position debugger: a position's curve over time (a Y chart) to steady physics; a character shakes grounded,
  and falls through the ground loading with unstuck off
