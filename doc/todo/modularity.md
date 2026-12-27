# Modularity refactors
Making the codebase more modular now

- core polish
    - move platforms out into its own module

- update the header generator to have no hard paths, it needs to go through each module under src and make a header file
    - remove hardcoded lists
    - build every module into a .o file
    - make sure the devops builds are using them
    - finish the tests polish first

### Module split (engine refactor)

The [modularity plan](../plans/modularity.md) covers build baselines, the Flecs macro changes and the later module-by-module rollout.
1. Audit `src/_/flecs` separately from the Core object split: align folder and file names with the project's existing module
   conventions, review non-standard groupings such as `comm`, and reduce the macro surface where that removes handling rather
   than hiding behaviour. No new `entity_*` naming layer
2. Remove `extern` completely: existing uses were temporary while ordering and module ownership were unfinished. Remove
   call-site ordering workarounds first, then replace shared-global linkage through proper module ownership, ECS data and
   explicit module APIs. Do not hide `extern` inside another macro and count that as removal

### Controllers only turns input into requests

Agreed 2026-12-28. It is near the top and can use everything, so what had no clear home was put there. A press becomes a request (wants to
jump, talk, use), the owner of the subject answers it. To move out, one at a time, after the input actions land:
- the dialogue files of controllers3/sys (begin, end, exit, face, player) to dialogues. Each kind of game finds who is aimed at its own way
  and links it as the character's target: under the crosshair, at the hand's ray, or the closest in front within reach (third person, top
  down, platformer). Use then asks to talk to it, dialogues checks and starts it. Today it only starts for a first person camera. Tried by
  the top down sample's villager
- where a player starts (game/town_placer.c) to towns, asked by a tag
- the parts of a player's character (pre/character3_player.c: inventory, skillbook, crafting, actionbar), each added by its module
- a game's start, spawning, respawning and pause (eve/game_start.c, game/) to games or players
- the character's journal (game/character_journal.c), to saves or characters
- one way to give an item, items', in place of the copies in quests, actions and pickups

### Lints on what modules use of each other

Once the ownership moves are done (2026-12-28), so that a new tangle is flagged as it's written. Source lints, in seconds like the
others, on `module_deps.sh --kinds` (each link's kind and place):
- a module that uses a new one by a call or a variable fails, the links of today in a text file (as bsh/lint/style.txt), one more is
  added there by hand and seen in review. Components and tags in a query are free
- an extern or a hand written declaration of another module's name fails
- a player's module (controllers) calling what another owns: input becomes a request there, the owner answers
- tests and dev tools are counted apart, or a new test would fail it

### Module tests

- Done (2026-12-12): every module audited ([module_tests.md](../plans/module_tests.md), all rows done); 14 modules run
  their app tests in their own builds (bsh/tst.sh `verified_modules`: dialogues sounds apps rendering textures geometry
  chunks particles lights models ui editor terrains huds), the rest headless there and app tests in the full app. The
  fixtures and their list: [engine/tests.md](../engine/tests.md#patterns) (Fixtures by module)
- Left in the full app until they have a fixture of what they use (each marked `zox_tst_set_full`):
  - `lines2_render`: its ui line needs a canvas (ui, above geometry)
  - `icon_bake`: a realm's item models (models, above chunks), wants a one-model fixture (queued: icon-bake-fixture)
  - terrains' streamed land tests (tables_stream, two_streamers, coop_streamers, stream_unload, lod_flyby,
    lighting_disabled, perf_terrain): nothing generates land in terrains' build (heights is above)
  - glow_views, lamp_views (the menu camera's post pass, the lamp model), terrain_render (the test level)
  - huds' exit_game, split_screen (a played game)
- Not opted in yet (their app tests run in the full app): npcs (`npc_attack_void`: projectiles apart from shader and ui
  resources), parts (`parts_tabs`: its populated parts canvas), towns (`home_ground`, `sea_level`, `lakes` and the
  rest need a generated realm fixture)
- Game tests, by design: the two process `network_pair` and its client; `model_shapes` (gam/zoxel/characters/tst/models) moves
  back as an engine test of general model shapes once it doesn't rely on zoxel's content ([current.md](current.md))
