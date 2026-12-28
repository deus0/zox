# How to write a sample

A sample is one small program in [sam](../../sam/readme.md) that shows one idea. A user reads it to learn the engine, and the engine
is tried out with it. It isn't a game: [game.md](game.md) is for those.

## 1. One idea

- Say it in one line before writing: "a window with a button that counts its clicks". Two ideas are two samples
- It needs only what the samples before it in the readme's table showed, and the new idea
- Under 100 lines. Longer is often a call missing from the engine: see [what's ugly](#5-whats-ugly-stays-seen)

## 2. The file

`sam/<kind>/<name>/_.c` (`<kind>` is a folder of the subject: core, rendering, ui; a name is in one kind only), all of it in one file, in this order:

1. `// <name>: ` and what it shows, then how to run it
2. Components and tags
3. Systems, then the static functions that spawn, then the observers that call them (a static function goes above its first use)
4. `import_zoxgame`: the engine calls it once, after its own modules
5. What a user should see, or the lines it logs, word for word

The folder's name can't be an engine module's (`ui`, `sky`): it builds, but `bsh/reload.sh` takes one for the other. A component can't
have the name of an engine component: that stops the build.

```c
void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "<name>";
    zoxd_int(Clicks);       // its components and tags, then its systems
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(button_start_event, [none] apps.ScreenReady);
}
```

## 3. When to spawn

| What it shows | Spawn it | From |
|---|---|---|
| nothing, it logs | in `import_zoxgame` | [hello](../../sam/basics/hello/_.c) |
| ui | on `apps.ScreenReady`, on the player's `CanvasLink` | [button](../../sam/ui/button/_.c) |
| a mesh | on `apps.ScreenReady`, a player's camera and the shaders are there by then | [cube](../../sam/rendering/cube/_.c) |
| boxes, for what isn't about meshes | the same, `spawn_lit_cube` | [fall](../../sam/physics/fall/_.c) |
| voxel land | once its realm's tilemap is drawn (`Generating` off the `Tilemap`) | [voxels](../../sam/terrain/voxels/_.c) |

- With a screen, `game_ui_players_ready_event` on `players.PlayersReady` gives each player a camera and a canvas
- A black screen: `zox_game_camera_mode` isn't set, so the camera has no field of view
- A mesh that doesn't show, with the camera mode set: log its `MeshIndicies` length and the camera's `Position3D`. The camera starts at
  z 3 and looks down -z
- Post processing (outlines, bloom, the tonemap, dark corners, grain) is off till a game turns it on, `zox_disable_post_processing = 0`. The sky's grain too, `render_sky_grain`
- What you spawn or add in a system or observer isn't there till it ends: `zox_has` and `zox_get_link` on it find nothing, and some
  helpers (`prefab_set_mesh_indicies`) then do nothing without a word. Give it all its data as you spawn it, a list built locally first
  and then `zox_set_ptr`
- A voxel realm needs two biomes or more, or it logs `No biomes on realm`, and a bricks block for its towns' walls

## 4. Write it to be read

- The same rules as the engine ([coding standards](../engine/coding_standards.md)): the `zox_` wrappers, a system's data by its query, state in
  components, no globals of its own
- A comment says what a user can't guess from the names, once in a sample
- A number has its unit (`// degrees a second`)
- `zox_set_name` keeps a name as written, `zox_set_unique_name` adds a number to it, which shows in the logs
- No helpers shared by samples: each reads whole by itself

## 5. What's ugly stays seen

A sample is the engine's first test by a stranger. A call with 14 arguments, a setting without which the
screen is black: don't hide it in the sample. Add a line to [bugs.md](../todo/bugs.md) if it's wrong or to
[refactors.md](../todo/refactors.md) if it's only hard, and make the sample shorter once the engine is better.

## 6. Check it

```bash
bash bsh/sample.sh <name>                        # play it
bash bsh/tool.sh play start <name>              # without a window, then a picture to look at (playtest.md)
bash bsh/tool.sh play first "wait 60"
bash bsh/tool.sh play stop
zox_tst_game=<name> bash bsh/tst.sh boots --fresh       # it starts, with no errors logged
bash bsh/tst.sh lint
```

- `boots` runs on OpenGL and stops once the shaders are ready: read `tst/play/game.log` too, for vulkan's errors and those logged later
- If `play start` fails it shows the build log's end, often only warnings: `grep error: tst/play/build.log`
- The first click only wakes the mouse: click twice in `play` before you think a button is broken

Then a line in [the readme's table](../../sam/readme.md), where it's read in the order of learning. CI builds and starts each sample of
`sam/` on every push, there's nothing to add for it. A sample has no tests of its own: what it shows is tested in the engine's module.

Its picture in the readmes is a gif: how it's played goes in bsh/tools/sample_gifs.sh, then `bash bsh/tool.sh sample_gifs <name>`.
