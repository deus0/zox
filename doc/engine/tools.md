# Tools

Scripts in [bsh/tools](../../bsh/tools) for looking into the game, not testing it: each runs the game with a flag of its
own that does one job and quits, and writes what it found in `tst/<tool>/`. Run one with `bash bsh/tool.sh <name>`
([bsh/tool.sh](../../bsh/tool.sh)), `bash bsh/tool.sh list` for them all. They aren't tests (`tst.sh all` doesn't
run them, nothing passes or fails), but tests can call the same functions.

How a tool is made: it lives in its module's `dbg/`, never in `tst/`. A launch argument of its own (`--maps`, `spawn_launch_args`) turns on a main thread
system (its query needs a tag only that argument adds, so it costs nothing till then) that sets up what it needs, waits for it, writes its output and
calls `engine_end()`. The script builds, runs the dev binary with the flag (hidden: `--background --nosaves`) and turns
its `.bmp`s into `.png`s if imagemagick is there.

Its script sources bsh/devops/pictures.sh, which builds and runs the game with no display and leaves pngs (bsh/tools/color_themes.sh
with src/colors/dbg/themes_view.c is the shortest example).
A grid round what a new viewer pictures, a cell a block: `spawn_view_grid` with its box and its camera, deleted with the page, and `view_grid_size` for its label ([src/debug/dbg](../../src/debug/dbg/view_grid.c)); behind `view_grid_on` it's the tool's `--grid`.

Older captures still run through the test runner (`zox_tst_set_tool`, listed as `[tst] tool: <name>`, in no suite): screenshot,
flyby, view_town, view_particles and others. They move to `dbg/` ([refactors](../todo/refactors.md)).

## Finding a module or a system

```sh
bash bsh/find/module.sh chunk                   # a module: its name, folder and doc
bash bsh/find/system.sh lod --module chunks3    # a system: where it's written, where it's registered, its query
bash bsh/find/observer.sh Generating            # an observer, the same: what reacts to a change
```

The word can be in a query too, i.e. every system that uses `RenderDistance`. In a terminal they show a list to type into,
with a preview. In a pipe or a script they print every match and ask nothing.

A tool, a build or a test with no game named uses the one in `bsh/shared/game.sh`; `zox_game_name=<name>` before it picks
another, of `gam/` or `sam/`.

## Terminal menus

`bash bsh/ui.sh` is the menu of the terminal menus in [bsh/ui/](../../bsh/ui): pick one, and it's back there when one is left.
`bash bsh/ui.sh stats overview` opens one straight, `list` names them. A new one is its script there, found by itself, its
second line saying what it is. What they share (tables, graphs) is in `bsh/ui/shared/`.

## Stats menu

```sh
bash bsh/ui/stats.sh                  # a full screen menu: a category, then a stat, its numbers shown as you move
bash bsh/ui/stats.sh list             # every stat, in a pipe a line each: name, category, what it shows
bash bsh/ui/stats.sh health_reach chunks   # one stat printed, a module for the ones that take one
bash bsh/ui/stats.sh --sort 3 code_tests   # by column 3, minus for the other way
```

In the menu enter opens a stat full (q goes back to the list), ctrl-s sorts by the next column, ctrl-o picks a module for the
stats that take one, esc goes back and ctrl-q quits. Without fzf it is bash's numbered lists. A pipe gets the same tables
with no colour and asks nothing, so a script or a test can read any of them.

- overview: size, reach, commits, tests and todo on one screen, from the quick stats
- code: size by module and its change since the baseline, tests against code, one module in depth, the whole
  breakdown, the biggest files (from [bsh/stats](../../bsh/stats))
- ecs: components, tags, systems and observers by module, systems by phase, the most queried components, how often each component is used, every system
  or observer of a module
- health: lint style's rules by module (`reach` first, a system fetching an entity not its own row), the files that reach
  most, every place of every rule in a module
- modules: the most used, the ones using most, one module's links (from [module_deps](../../bsh/devops/module_deps.sh)), each
  link by its kind. It is the worst of the names it uses, told by the line that declares each:
  - externs: a name of the other module declared by hand in a `.c`, an `extern` or a prototype. The worst: it hides the use, and could be
    of a module later in the order. The generated headers have it already, or the code is in the wrong module
  - calls: a function, a macro or a C type. These tie two modules' code together, so look at them next
  - variables: a global, a setting, a table, a prefab or a `#define` of a value
  - ecs: components and tags only, what they are for
  - It can't tell a component in a system's own query from one fetched from another entity (`health_reach` does), or a use in a
    test from one in the game. `bash bsh/devops/module_deps.sh --kinds` prints every name with its place
- tests: test files by module, the slowest tests and how long they take, from CI's last run of master (its
  tests release, fetched at most once an hour)
- git: the files changed most, commits by day, this week's change by module
- todo: open items by file in [doc/todo](../todo)

A stat is a function in [bsh/ui/stats/](../../bsh/ui/stats) under a line `#: what it shows` (`[module]` in it takes a
module, `(slow)` takes seconds: the menu runs it once opened and keeps it for the session), and it is in the list and the
menu with nothing else. Each prints a summary above its table, from the same rows: a stacked line, bars or columns from
[bsh/ui/shared/graphs.sh](../../bsh/ui/shared/graphs.sh) (parts differ in fill character as well as colour). Its table comes from `table` ([bsh/ui/shared/table.sh](../../bsh/ui/shared/table.sh)): aligned columns, text
bars, `--sort` and `--bar`. Nothing builds or runs the game and nothing tracked is written (`code.sh --no-report`).
[bsh/tests/stats_menu.sh](../../bsh/tests/stats_menu.sh) runs every stat in a pipe.

## Documentation tools

Run these from the checkout. Pass files or directories to scope the command. The default scope is `doc/`.

```sh
bash bsh/docs/check.sh doc/patterns
bash bsh/docs/stats.sh --all doc/patterns
bash bsh/docs/module_map.sh chunks --open
bash bsh/docs/find.sh --headings 'process|graph' doc
bash bsh/docs/find.sh --section '^## 9\. Git$' doc/howto/onboarding.md
```

- `check.sh` checks local Markdown destinations, heading anchors, explicit HTML anchors and concrete
  inline source paths under `src/`, `gam/`, `bsh/` and `res/`. It skips external URLs and fenced examples.
  Source links can use `:12` or `#L12` for a line. Any issue gives a nonzero exit status.
  The generated headers `src/modules.h` and `src/_/_.h` can be absent in a clean checkout when referenced without a line or anchor.
- `module_map.sh` draws which module uses which (needs graphviz), low ones at the bottom, a link against the import order in red.
  With a module it draws all it uses and all that use it. `--all` draws every link, which only helps zoomed in.
- `stats.sh` shows directory totals. `--all` adds individual documents. Estimated tokens are bytes
  divided by four, rounded up.
- `find.sh` takes a case-insensitive ripgrep expression and prints paths, line numbers and excerpts.
  `--headings` searches ATX heading lines. `--section` matches headings and prints the Markdown from each
  matching heading through its subsections, stopping at the next heading of equal or higher level.
  `--all` shows every match or issue in the search and checker.

## Screenshots

`bash bsh/tool.sh screenshot` captures what the player sees once spawned, to `tst/screenshot/<flags>_<time>.png`, so
runs never overwrite each other (`xr-sim_vulkan_20261211_093509.png`):

```bash
bash bsh/tool.sh screenshot                          # the player's view, a png
bash bsh/tool.sh screenshot --xr-sim                 # the XR simulator's two eyes side by side (1440x720)
bash bsh/tool.sh screenshot --xr-sim --vulkan        # the vulkan build
zox_tst_seed=666 bash bsh/tool.sh screenshot --bmp   # the same world each run, a bmp
```

It runs the screenshot capture through `bsh/tst.sh` (`zox_tst_screenshot=<file>` names it); its other flags are the
game's. A screenshot's format is its extension: `.png` to look at, `.bmp` for tests to read back
([graphics/fun/screenshot.c](../../src/graphics/fun/screenshot.c)).

## web_view: a page in a headless browser

`bash bsh/tool.sh web_view <game> --args "--autostart" --wait 30` opens a game's web build (made by `bsh/devops/web.sh`)
and saves a picture and the page's console to `out/web_view/`. It fails if the page had an error. It can press keys, run
javascript and take more pictures on the way, and opens any other page too, i.e. the site's. Its options are at the top
of [web_view.sh](../../bsh/tools/web_view.sh). Drawing is in software there, so give a game time.

## view_character: a character from every side

```bash
bash bsh/tool.sh view_character elder,villager              # a row each: pictures, a gif and an mp4
bash bsh/tool.sh view_character guard --mp4 --panel side --size 1920x1080
bash bsh/tool.sh view_character villager --builds --seed 7   # lean, muscular, average, fat, both
bash bsh/tool.sh view_character elder --mp4 --layout 2x2         # square, 1080x1080 unless there is a --size
bash bsh/tool.sh view_character elder --holds sword            # in its hand in place of its own
bash bsh/tool.sh view_character merchant --builds --bare     # each body without its clothes too, a row above itself in them
bash bsh/tool.sh view_character villager --crowd 24          # so many of a kind, each its own, and their genes in words
bash bsh/tool.sh view_character villager --crowd 12 --faces --panel side   # their heads alone, close
bash bsh/tool.sh view_character merchant --painted           # the skin painted by the bones that move it
bash bsh/tool.sh view_character merchant --builds --joints   # every joint through all it can do, for tears and skin through cloth
bash bsh/tool.sh view_character villager --parts              # one picture: it stands beside its open Parts window
pictures_game=zoxel bash bsh/tool.sh view_character eve --character-res 5    # another game's kind, at a Character Res
pictures_game=zoxel bash bsh/tool.sh view_character eve --character-res 6 --turn 6,30 --beside gam/zoxel/res/graphs/people/eve.graph   # eve_turn.mp4: in the game, its parts, never cut
pictures_game=zoxel bash bsh/tool.sh view_character eve --character-res 6 --turn 6,30 --nostudiolight   # without the studio light (--studio-shadows adds its shadows)
pictures_game=zoxel bash bsh/tool.sh view_character eve --character-res 6 --turn 6,30 --smooth-models  # without its steps
```

A realm's kinds (elder, merchant, guard, villager, slime, jelly, ghost, critter, or a kind's own name) alone on plain ground: front, left, back
and from above, still and walking, in `out/view_character/` or `--out <folder>`. It leaves `<kinds>_idle.png`, `<kinds>_walk.png`,
`<kinds>_walk_strip.png` (a step cycle's eight moments), and `<kinds>.gif` and `<kinds>.mp4`, which loop. The distance is the same for
all as many blocks tall, so two pictures compare. `--layout` places each kind's four
panels in the pictures and clips, `4x1`, `2x2` or `1x4`; without it a clip has what fits its size best. The game draws it by `--view-character`
([view_character.c](../../src/npcs/dbg/view_character.c)), every frame a thirtieth of a second however slow the computer.

`--crowd <n>` is for what makes each of a kind its own ([genetics.md](../modules/genetics.md)): n of the first kind (32 at most), one panel each, still.
`--res 5,3` changes Character Res to each while they stand, a picture at each and a strip of the frames between.
`<kinds>_crowd.png`, or `<kinds>_faces.png` with `--faces`, and `_<panel>` after it for another side than the front. It says each one's seed, height and genes.
`--turn 6,30` turns the kind once round in 6 seconds at 30 frames, `<kinds>_turn.mp4`, with `<kinds>_turn.png` from four sides. On the left as the game draws it, next the
same body as the game put it together from its parts, drawn by `view_model`, and with `--beside <graph>` the whole body that graph grows, never cut, at the same depth. The
same camera for all, so the first two compare the light and the last two compare the voxels. `--smooth` gives the last two a surface as marching cubes make it.

`--joints` sets the bones straight from each joint's own axis and limits (no walk, physics or ik): alone from end to end, all of a limb's at their
ends, both sides together, then 32 at random. In words, a line a joint: `left elbow past 95 bent, at worst 160 bent: 12 faces torn by city
coat 12`. Torn: a face between two parts that aren't joined drawn past twice its length. Seen into: the inside of the skin, two pixels wide or
more. Bone: a voxel out in the air of a colour its part has only inside it.
Limbs inside each other are counted apart, that isn't the clothes' fault. `<body>_joints.png` has each joint at its worst: what's wrong in
red, painted by bone, and as it looks. About 15 seconds a body

## view_structure: a building from every side, and a day over it

```bash
bash bsh/tool.sh view_structure elder,house                # a row each: front, side, back, above, inside
bash bsh/tool.sh view_structure elder --time night         # noon, night, dusk, dawn or an hour
bash bsh/tool.sh view_structure elder --day 12             # a whole day over it in 12 seconds, a gif and an mp4
bash bsh/tool.sh view_structure elder --turn --panel front # the camera once round it
bash bsh/tool.sh view_structure elder --town               # where it stands in a generated town
bash bsh/tool.sh view_structure shop --town --people --live 20 --panel over   # what goes on in its whole town, from above
```

A town's kinds of building (`home_types`' names, or `portal`), in `out/view_structure/` or `--out <folder>`: `<kinds>_<time>.png`, or
`<kinds>_day` and `<kinds>_turn` clips. The views come from the building's own size, door and storeys, so a new kind needs
nothing here: four from outside, one of its front from the street, then in each storey one by the door looking in and one from the far corner looking back, its cellar last. A clip shows
the front and the inside, `--panel <views>` picks others.
- Alone on flat ground it's a town of its own with no walls, nobody about; `--people` has who lives there, and what's wild
- Drawn on the gpu, a minute for all its views. `--software` is for a machine with none: near a minute for one view, up to eight for a
  shop's eleven, a day many times that
- `--seed` the realm's, `--size <WxH>` a panel's in a picture, the whole of a clip
- The game draws it by `--view-structure` ([view_structure.c](../../src/towns/dbg/view_structure.c)). What it shares with view_character is in
  [view.c](../../src/cameras/dbg/view.c) and [pictures.sh](../../bsh/devops/pictures.sh)

## view_navi: what npcs' ai is up to

```bash
bash bsh/tool.sh view_navi                      # the closest town to the first region's middle, from high above
bash bsh/tool.sh view_navi 30 --beside critter  # half a minute along with a critter there, or a monster, a villager, or a kind by its name (eve: nothing painted)
bash bsh/tool.sh view_navi 60 --beside villager --time 17.4   # home at dusk, its clock going on as in play
bash bsh/tool.sh view_navi 60 --beside villager --time 17.4 --text   # the same evening in words, no gpu nor screen
```

`heat_<town or kind>.mp4` and a still in `out/view_navi/` or `--out <folder>`: the ground painted by its [heat](../modules/navi.md), from the
theme's coldest colour to its warmest and nothing where nobody can stand, and live over it a line from each npc to where it heads.
- It's one view ([src/ai/dbg](../../src/ai/dbg/_.c)), what's shown of npcs' ai is a part of it
- In a game it's the gizmos window's "Npc Gizmos", or `--npc-view`
- Over one npc is what it's up to, a line a part: what it **does** and **why**, where **to**, who it goes **round** or waits for, whom it **sees**, the
  ground it's **on**, its **brain** and its **home**. A dash is nothing to say
- Whose: in a game the last one you looked at (within 24 metres), or the one inspected in the editor: click it in the Scene window. One with a
  brain has the inspector's **open brain** row. With `--beside` the one the film goes along with
- As text: `--text` writes them every 2 seconds into `heat_<kind>.txt`, with the hour. In a game played from a shell `npc villager`, or a name or
  number ([play](../howto/playtest.md#playing-from-a-shell-the-control-pipe))
- Another part: a function that writes its line, given to `npc_says_add(world, "name", ...)` by the module whose data it is
  ([npcs/dbg/says.c](../../src/npcs/dbg/says.c)). It only reads. Of several by one name the first with something to say is shown
- The town and its clip are view_structure's (`--live`, `--panel over`, `--npcs`, `--beside`), so its options go on to it
- Npcs spawn as far as the "Npc Range" setting, and only their chunks have a heat
## view_motion: what a body does on real ground

```bash
bash bsh/tool.sh view_motion death --game zoxel               # a gif, an mp4, a strip of moments, its numbers
bash bsh/tool.sh view_motion death --game zoxel --mp4 --slow 4 --panel side
```

A realm's character (`--kind`, a villager unless said) lands on a floor with collisions and gravity, stands a moment, and it's done to it
as the game does it, filmed from the front, left, back and above in one run. `out/view_motion/<motion>_<kind>.txt` has how far a planted
foot slid, how far a hand was off what it reached for, its lowest bone under the floor and how long till it's still. `--fps 60` steps the
game that often, a frame each however slow the computer. Its realm needs characters, so the cube won't do: `--game`.
The game films it by `--view-motion` ([view_motion.c](../../src/npcs/dbg/view_motion.c)).

`ice` is two villagers and a guard side by side, from stone onto the realm's ice: one walks on, one stops and turns round, one runs, and the first is
shoved near its end. `crossing` is the same on stone all the way. `--shove <m/s>` sets that shove and `shove`'s, `--grip` the ice's friction.
`rise_back`, `rise_front` and `rise_side` knock it over that way and film it getting up. `--panel side` or `front` shows it closer.
`--panel eyes` films from where a headset on it would see (`stand_place`).

```bash
bash bsh/tool.sh view_motion stand,walk,run --game zoxel --falls 60 --shove 0,2.5,3.5 --grip 1,0.15 --fps 60,30
```

`--falls <seconds>` films nothing and counts how often one falls: eight of a kind, no two alike, on their way back and forth, each kicked every 4
seconds from its own side. A line for each shove, grip of the floor, kind and frames a second asked. No window and no graphics card, a minute of
eight takes about half a minute.

## view_ways: who gets past whom

```bash
bash bsh/tool.sh view_ways street,doorway --game zoxel       # or stood, post, wall, all
```

The same villagers on their way past each other and what's between, side by side by each way there is of walking to a point: straight at it, going
round as npcs do (`WayRound`), by a brain (`spawn_steer_brain`). `out/view_ways/<scene>.mp4`, a strip of moments, and who got there, in how long and how long they
touched. The game films it by `--view-ways` ([view_ways.c](../../src/npcs/dbg/view_ways.c)).

## play: the game played from a shell

`bash bsh/tool.sh play start`, then `bash bsh/tool.sh play <shot> "click 230 230" "key f1" ..`: the game offscreen,
played through its control pipe (`--control`), a screenshot after each batch in `tst/play/`. It keeps running until
`play stop`. See [playtest.md](../howto/playtest.md).

## level: one puzzle on its own

`bash bsh/tool.sh level [<game>] <level>` starts a game right in `res/graphs/<level>.graph`, in a window to play by hand, seconds after it's asked. A puzzle that's a file of
its own needs no walk through those before it. It's the binary that was built last; `--build` builds first.

```
bash bsh/tool.sh level zoles lab_4                            # played by hand
bash bsh/tool.sh level zoles lab_4 --plays                    # both robots play it by res/plays/lab_4.play, with no window
bash bsh/tool.sh level zoles lab_4 --plays --shots 2 --task chambers
```

`--plays` takes a picture each `--shots` seconds (3) and exits 1 unless it's solved. Its pictures, `play.log` and `state.txt`, where everything was at the end, are in the game's
[output folder](#where-output-goes), under the level's name.

## Where output goes

What a tool or a task makes to be looked at, pictures, sheets and logs, goes in `out/<date>/<task>/` of the game's repository: `out/2027-01-01/chambers/`. Git leaves `out/`
alone. Scratch that nobody looks at stays in `tst/`.

## bsh/reload.sh: a program kept open
A headless program stays open, a change is built alone and loaded into it, and `bsh/tst.sh` runs its tests there: about a second
from an edited line to its test's result ([how](modules.md#loaded-again-while-it-runs), linux x64).

```bash
bash bsh/tst.sh pal_rules              # what changed is taken in, then the test runs in a copy of it. None open: it's started, a minute or more
bash bsh/tst.sh pal_rules --fresh      # a program of its own
bash bsh/reload.sh                     # what changed is taken in, no test run
bash bsh/reload.sh --restart           # a component or core changed: it says when
bash bsh/reload.sh --stop
```

- `--game <name>` with any of them: each game has its own open, the cube unless said. A test runs in the newest built that has it
- `tst.sh` says which first, `in the open program` or `fresh` and why: a test that isn't headless, an option that needs a program of
  its own (`--vulkan`, `--gdb`, `--repeat`, `--module`). Suites and lints are always fresh, and all of ci's (`CI` set)
- What can't be loaded into it (core, a component) starts it again by itself, as long as a build, and the next test is quick again
- A test in it takes no place in the line of runs ([tests.md](tests.md)), only its start does
- Changes are found by the sources' content against what the program was built of, so a commit or a checkout is no different
- Each test's copy (a fork) begins on the world as it was started and leaves nothing to the next. Its output is in
  `tst/reload/<game>/tests/`
- Several callers at once are fine: one takes the changes in, the others wait for that, then their copies run side by side
  (`bash bsh/tests/open_callers.sh` checks it with ten)
- `--fresh` decides before a commit: everything built as it is, a world of its own

### On windows

Windows itself can't yet ([todo](../plans/dynamic_modules.md#steps-each-with-its-test)), it says so. With `--wsl` it's done in wsl:

```bash
bash bsh/reload.sh --wsl --game zeland         # the first copies the worktree and builds it all, minutes
bash bsh/tst.sh npc2_drives --wsl --game zeland
```

- An edit is tested in 3 to 4 seconds
- Its copy is on wsl's own disk, `~/.cache/zox/<folder>`, one a worktree: what changed here is copied first, each time. Its logs and builds
  stay there
- It needs a wsl with `build-essential` (`zox_wsl=<name>` picks one of several)
- It's the linux build: what only windows does (its headers, a path, `long`) is seen by a `--fresh` run without `--wsl`

## view_graph: a realm's graph in the editor

```bash
zox_game_name=zoxel bash bsh/tool.sh view_graph                        # the biggest graph in a generated realm (seed 666)
bash bsh/tool.sh view_graph head                   # the first graph named "head"
bash bsh/tool.sh view_graph organ                  # the graph every realm's organ is made by
```

A zoxel realm generated on the menus, one of its graphs opened in the editor's nodegraph window
([editor/ins/nodegraph.c](../../src/editor/ins/nodegraph.c)), saved to `out/graph_view/1_graph_view.png`: the
game's `--graph-view` (src/editor/dbg/graph_view.c). In the game itself: the inspector's "open graph" row.

## Brain

A brain in text, for looking into how one learns or trying one out with no game ([neurals](../design/neurals.md)): made, run, shown things,
rewarded and edited by the lines of a file, and printed as it goes. The same functions a game uses, on the running program's frames.

```sh
bash bsh/tool.sh brain bsh/tools/brains/choice.brain    # learns three actions, then a neuron's added and one taken out
bash bsh/tool.sh brain -                                # the lines typed or piped in
bash bsh/tool.sh brain --build <file>                   # built again first, after a change to src/neurals
```

A neuron goes by a number, one of a cluster's as `10.3`. `4-9` and `10.0-7` are many at once. After a `#` nothing counts.

| Line | Does |
|---|---|
| `neuron 5-12 tanh bias 0.1 hold 0.9 threshold 0.05 rate 0` | small neurons, or new settings for those there are, any of them left out (also `linear`, `relu`). `neuron 10.3 tanh` is one of a cluster's |
| `neuron 1-4 sense 0` | senses, and what they sense |
| `cluster 10 16` | a cluster of 16, `rate` after it for its own, `attention 0.5` for how much it calls to run, `thinks 10` for how often |
| `hear 5-12 1-4 ~0.5` | each of the first hears each of the second, by a weight or a random one up to `~` that. Again for a new weight |
| `cut 5 1`, `remove 5` | a link gone, a neuron gone and all links to it |
| `steer 10 5 activity -0.5` | what 5 says turns 10 by that much: its `sense`, `excite`, `threshold`, `hold`, `rate`, `activity`, or a cluster's `attention`. 0 for no more |
| `act 13-15` | outputs the brain picks from, action 0 the first. A single one is a yes or no |
| `brain rate 0.02 fade 0.8 curious 0.05 pace 4 seed 3` | how fast it learns, how much of a trace a frame leaves, how often it tries anything, draws a second |
| `brain attention 2` | how many clusters that have an attention run at once |
| `brain thinks 15` | how many times a second, 0 every frame |
| `say 5 1`, `reward 1` | a signal or a reward by hand |
| `run 10` | so many frames, 60 a second |
| `pause`, `step 1`, `go` | it stands still and can be edited, goes on for so many frames, or for good. What it does after is what it would have done |
| `play choice.shown 200` | the situations of a file, times over, with how many it got right. A line of it is frames, what each sense gets, `= 1` the action wanted: rewarded 1 or -1 by it |
| `pendulum height 0.9 late 0.07 pushes 0.8 by brain` | a body's centre over its feet to keep up, any of them left out: metres up, seconds its signals are late, the hardest push of what its feet could hold, one each 2 seconds. Its first 6 neurons sense it, it does one of 5 (nothing, ahead, back, left, right) and is rewarded by it. `by spring` is today's balance rule and `by told` that told how late it is, to compare. `print` says how often it lost its footing (`bsh/tools/brains/pendulum.brain`) |
| `print`, `print all` | all of it as lines, what each says and each link's trace after the `#`. A cluster over 32 neurons is summed up without `all` |
| `changes` | only the lines that differ since the last `print` or `changes` |
| `brain room 30 wait 10` | it grows, up to 30 neurons, a look at how it does each 10 seconds |
| `save my.brain` | written to a file that makes it again |
| `graph my.dot` | as a graph for graphviz: neurons nodes, links arrows, steering dotted |

Its code is [src/neurals/dbg](../../src/neurals/dbg/script.c).

### A brain in the window

The same file, seen in the [editor's window](../modules/editor.md#brains):

```sh
bash bsh/tool.sh view_brain my.brain --out out/brains    # its pictures, drawn by software with no display
bash bsh/tool.sh view_brain my.brain --open              # a window of its own, to look into it and edit it
```

Lines only for it, each done once what's before it is:

| Line | Does |
|---|---|
| `show pick 5` | that neuron picked, 0 none |
| `show shot thinking` | a picture, `thinking.png` |
| `show clip 90` | a gif of the next 90 frames, named as the file, the lines after it done meanwhile |

Each frame is drawn, so long learning is quicker with the brain tool: what it prints is a file that goes on from there.

## Poly models

A model of `res/graphs/poly` as a picture, drawn by the game's own renderer in the [turntable](../../sam/nodes/turntable/_.c), 3 seconds each once that's built:

```bash
bash bsh/tool.sh view_poly robot "cake layers=4"        # out/view_poly/robot.png, cake_layers=4.png
bash bsh/tool.sh view_poly robot --from 35 --down 10    # from where round it, and how far down on it: -25 looks up at a lamp
bash bsh/tool.sh view_poly fountain --turn --graph      # a gif all the way round, and a picture of its nodes
```

It says what's wrong in the file, and which faces lie on each other. To work on one with it open: `bash bsh/build.sh turntable --run --model robot`, then save its file.

How unlike a model's seeds are, in numbers and sheets: sixteen of each, each built by itself, from four sides, no gpu. 22 models in 5 themes are 15 minutes, one is seconds:

```bash
bash bsh/tool.sh model_variety crate robot                              # out/<date>/model_variety: report.md, a sheet each
bash bsh/tool.sh model_variety robot --themes 1,2,3 --first 17          # in three realms' colours, seeds 17 to 32
bash bsh/tool.sh model_variety robot --name after --against out/<date>/before    # and what changed
```

It ends with 1 if one isn't made, or the same seed isn't the same again. What its numbers say: [builder](../modules/builder.md#how-unlike-its-seeds-are).

## Nodegraph

Run a saved model or texture graph through its content module. The first run
builds a headless binary for that module. Later runs reuse it. Outputs default to
`out/<nodegraph_name>/` at the repository root, using the template name or input
filename stem. Use `--output` to keep separate runs for comparison.

```bash
bash bsh/tool.sh nodegraph --schema
bash bsh/tool.sh nodegraph --template coin
bash bsh/tool.sh nodegraph --template texture-noise --depth 6 --seed 42 --metrics
bash bsh/tool.sh nodegraph --template texture-noise --seed 42 --preview
bash bsh/tool.sh nodegraph --template gravity-cube --frames 4 --depth 4
bash bsh/tool.sh nodegraph --input head.graph --depth 6 --seed 666 --seeds 2 \
    --snapshots --views --metrics --output tst/nodegraph/head-baseline
bash bsh/tool.sh nodegraph --input head.graph --depth 6 --seed 666 --seeds 2 \
    --set node:1:Shape3Size=8,11,12 --snapshots --views --metrics --nobuild \
    --output tst/nodegraph/head-edited
```

Use an editable property on the specified step or target a named graph variable
with `--set var:NAME:PROPERTY=VALUE`, a step's input by its role with `--set node:STEP:PinA=VALUE`. Model graphs accept MagicaVoxel (`.vox`),
native octree (`.zvox`), and Shape3 graph bindings. Texture graphs accept Shape2
graph bindings. Replay
bindings from `settings.txt` when reopening a resolved graph that uses external
assets.

Each run writes its resolved graph, settings, generation log, and JSONL metrics.
Model results include `.vox`, `.zvox`, and front-view `.png`. Use `--views` for
right and top previews. Texture results are RGBA PNGs with sides of `2^depth` pixels.

The final result uses `seed-N` and snapshots add `-step-NN` in execution order.
Use `--no-snapshots` for final results only. Model runs with `--frames N` use one
seed across all frames and add `-frame-NNN` in frame order, starting at zero.
Multi-seed model runs write a comparison of the front previews in seed order.

`--preview` writes `nodegraph.png` in the same output directory. An isolated
Editor build opens the resolved graph offscreen and restores its asset
bindings. The picture shows the first seed and frame in the editor's graph
layout, including its step images and final result. The tool sizes the canvas
for the graph at normal label size and hides the menu and window controls.
Execution reads left to right within each band. Inputs sit on the left and the
final result sits on the right. Ordinary exports run headlessly, and
`--preview` includes step images even when `--no-snapshots` skips individual
snapshot files.

The dotted canvas follows the graph as you pan and zoom. Green headers mark
entries, amber headers mark terminal nodes, and blue headers mark processing
steps. The white sockets beneath a header carry execution. Side sockets use
the data type's color. Editable values sit in inset fields next to their
labels, and snapshots sit in the darker wells below the properties.

Click **Start** or its output socket, then click a node's execution input to
set the entry. Repeat the connection to disconnect it. An execution output
can also insert a loose node into a model or texture chain. Use the canvas's
right-click menu to create nodes and typed variables. Right-click a node's
title and choose **Move node**, then right-click the destination.

Select a variable or data output, then select an input's socket or label to wire it.
The editor checks value types and execution order. Right-click a connected
input and choose **Disconnect** to restore its local value. Edit local
numbers, vectors, and colors in their fields, then press Enter. Booleans
use toggles and WFC mode uses a dropdown. Click **Properties** to fold away
node settings such as box dimensions, color ranges, and solver settings.

Edits affecting execution queue a fresh preview. The current run finishes
on its own copy while the editor accepts more changes. The next run uses
the latest values and wiring. Texture previews use the graph's color and
frame settings, with the random seed controlled by **Next seed**.
Step snapshots appear under the properties,
and the output connects to the final result. Use **Save graph** and
**Open saved** in the canvas menu to round-trip edits and authored positions.

See the [nodegraph file format](../io/nodes.md) for saved values, links, layout
hints, and external bindings.

Run `bash bsh/tests/nodegraph_preview.sh` to verify model, texture, and large
graph captures. Use `--build` to refresh the binaries or `--nobuild` to reuse them.

Run the reusable examples in [raw/graphs](../../raw/graphs) with:

```bash
bash bsh/tool.sh nodegraph_examples --seed 666
```

Find the exports in `out/graph-examples/seed-666/`. The runner generates the
head and coin first, then binds their native voxel files to the WFC graphs.
WFC2 also loads the checked-in Shape3 guide. The branching texture graph
uses `--layout-only` to capture both branches and their shared variables.
Executable texture and model stacks run a single chain.

A sound graph (`--template` and its name in `res/graphs/sounds`, or a file of raw/graphs/sounds) exports a second of its sound at a3 as
`seed-<n>.wav`, and each step's signal as `seed-<n>-step-<k>.wav`. `bsh/tools/wav_check.c` checks the sound (clipping,
holes, clicks) and draws each wav's waveform beside it, whole above and a hundredth of a second below. A slow oscillator
(a harmonic of 0.0227 is 5hz) wired to an amplitude or a phase makes a tremolo, a vibrato or a fade.

`timings.tsv` reports the elapsed generation and preview times separately,
including each process's startup and file export. Preview timings exclude
build time and include the editor replay, rendering, and PNG capture.
Each `preview.log` also records the canvas's UI entity count, time to settle,
and mean wall time across three settled frames. These readings include the
editor frame and software rendering.

`metrics.jsonl` records elapsed generation time before export. Model runs also
record WFC attempts, fallbacks, failures and peak solver workspace. The process
report records startup time and Linux peak RSS. The launcher records the
binary size in `binary-bytes.txt`.

Sample headless Linux release runs with snapshots enabled and seeds starting at
666. Generation time excludes file export.

| Template | Inputs | Startup | Mean generation per result | Peak RSS |
| --- | --- | ---: | ---: | ---: |
| Coin | Depth 6, two seeds | 39.3 ms | 3.19 ms | 28.7 MiB |
| Texture noise | 32 × 32, two seeds | 15.4 ms | 0.65 ms | 13.2 MiB |
| Gravity cube | Depth 4, one seed, three frames | 37.4 ms | 2.94 ms | 30.6 MiB |

An isolated Linux release run of the same depth-6 head graph across 16 seeds
used a 4,011,696-byte binary. These timings include graph scheduling.

| Snapshots | Startup | Mean generation per seed | Peak RSS |
| --- | ---: | ---: | ---: |
| Off | 40.8 ms | 4.73 ms | 31.5 MiB |
| On | 40.9 ms | 7.68 ms | 40.8 MiB |

Run `bash bsh/tests/nodegraph_cli.sh --build` for the focused CLI regression.
To check editor compatibility, run the existing editor save test with a CLI
export as an additional fixture:

```bash
zox_tst_cli_graph="$PWD/out/coin/resolved.graph" \
    bash bsh/tst.sh nodegraph_save --module editor
```

To generate a WFC2 chicken head, first export the base head graph at depth 4
to `tst/nodegraph/head-source`, then create a guide and bind both models.

```bash
bash bsh/tool.sh nodegraph --template shape-box --depth 4 --output tst/nodegraph/guide
bash bsh/tool.sh nodegraph --template wfc2 --depth 4 \
    --bind source=tst/nodegraph/head-source/seed-666.zvox \
    --bind detail=res/voxes/characters/chicken.vox \
    --bind guide=tst/nodegraph/guide/resolved.graph \
    --set node:1:Shape3Position=1,7,0 --set node:1:Shape3Size=8,11,12 \
    --snapshots --views --metrics --output tst/nodegraph/chicken-head
```

For a matched automatic discovery comparison, keep the graph, input bindings,
depth and seed range fixed and change only the enable byte.

```bash
for discovery in 0 1; do
    bash bsh/tool.sh nodegraph --template wfc2 --depth 4 --seed 666 --seeds 32 \
        --bind source=res/voxes/blocks/flower.vox --bind detail=res/voxes/blocks/flower.vox \
        --set "node:1:WfcAutoFeatures=$discovery" --nobuild \
        --output "tst/nodegraph/flower-features-$discovery"
done
```

An enabled node writes `features-STEP-source` and, for WFC2, `features-STEP-detail`
as CSV, JSON and a front projection PNG. The CSV gives each site's coordinates,
material, score, class flags, material-cluster ID, occupied-neighbour mask and
mirror-axis mask. Class flags are material 1, surface 2, protrusion 4, bridge 8,
and mirror 16. The neighbour mask uses −X, +X, −Y, +Y, −Z, +Z in bit order.
Red in the preview marks material sites, green marks thin structures, and blue
marks mirror matches. `metrics.jsonl` records the feature and connectivity counts,
occupancy hash, and WFC time per seed in both runs. See [Models](../modules/models.md#automatic-wfc-feature-discovery)
for property ranges and benchmark results.

Enable hierarchy on the WFC step and request snapshots to inspect its passes.

```bash
bash bsh/tool.sh nodegraph --template wfc2 --depth 4 --seed 666 \
    --bind source=res/voxes/blocks/flower.vox --bind detail=res/voxes/blocks/flower.vox \
    --set node:1:WfcHierarchy=1 --set node:1:WfcHierarchyLevels=3 \
    --snapshots --metrics --output tst/nodegraph/flower-hierarchy
```

Each `seed-N-step-STEP-scale-FACTOR.png` shows the front and right views of one solved lattice.
Scale 1 is the finest solver lattice. The usual final model previews also include WFC2's full-volume projection.
For an off/on comparison, hold all properties and the seed range fixed except for `WfcHierarchy`. Use
`structure_overlap / structure_union` from `metrics.jsonl` for the occupancy intersection-over-union
against the source sampled in the output box. The report also records solved and skipped coarse passes.

## portals: which towns lead where

```bash
bash bsh/tool.sh portals            # seed 1, 96 x 96 regions round the middle
bash bsh/tool.sh portals 666        # another world
```

The portals between towns ([portals](../modules/portals.md#between-towns)) as planned from the seed, over the continents' land, in
`out/portals/` (`src/towns/dbg/portals_map.c`): `<seed>_portals_map`, a dot a town and a bigger one a city, the two of a pair in the
same colour, grey for one without; `<seed>_portals_links`, the same with a line from each to its other. Pngs with
imagemagick, bmps without.

## maps: world generation as images

```bash
bash bsh/tools/maps.sh                 # seed 666, tunks only (~17s)
bash bsh/tools/maps.sh --seed 42       # another world
bash bsh/tools/maps.sh --chunks        # chunks too, for the top blocks map (~60s)
bash bsh/tools/maps.sh --nobuild       # the last build
```

The maps of the 3 x 3 regions round region 0, 0 (1536 x 1536 blocks with 16 block chunks), a pixel a block, x to the
right and z down from the regions' low corner, in `tst/maps/`:

| Map | Shows |
|---|---|
| `height` | the ground, dark low to light high, water blue over it |
| `biome` | a colour a biome |
| `vegetation` | dirt, grass, weeds, trees, flowers (what the tunk planted) |
| `town` | towns' maps: walls, gates, homes, roads, street lamps, highways |
| `blocks` | each column's top block's colour (`--chunks` only) |
| `lod` | each tunk's lod, dark coarse to light full: maps far from the middle are coarser |
| `overview` | heights with towns and highways over them, region borders white |

What the regions planned is written beside them (`src/towns/dbg/maps_plan.c`), as the data and not its pixels:

| File | Holds |
|---|---|
| `plan` | over the heights: mountains white circles, towns violet with their gates red, dungeons pink, tunnels brown with their mouths orange, nodes white; a road green on its ground, yellow filled, red cut, cyan over water; a link left out dashed dark red |
| `regions_mountain` | what mountains add to the land, brighter the more |
| `zones.tsv` | each town (its gate), mountain and dungeon: its middle, size (a mountain's radius) and ground |
| `caves.tsv` | each tunnel's segments, its radius, whether it's a mouth |
| `nodes.tsv` `highways.tsv` | the lattice's nodes, kept or left out; each road's ends, drawn or why it was left out |
| `along.tsv` | each road a block at a time (8 with `--regions`): ground before it, water, its deck, what its tunk drew (height, town map, lod), the highest tunnel under it |
| `dump.tsv` `legend.tsv` | the dump's facts (seed, blocks a pixel, the sea, its maps); what each map's colours are, by value and name |

```bash
bash bsh/tool.sh maps --full           # every tunk at full detail, so along.tsv compares blocks (~30s)
bash bsh/tool.sh maps --side 203       # a road of the last dump from the side, by its id: side_203.png
zox_maps_out=out/a bash bsh/tool.sh maps    # another folder, to compare two
bin/maps roads tst/maps --roads         # a line a road
bash bsh/tool.sh maps --regions 8      # 17 x 17 regions, 8704 blocks a side, no tunks (~30s with no build)
```

`--regions <n>` draws far past what tunks reach ([maps_regions.c](../../src/towns/dbg/maps_regions.c)): the regions alone
are loaded, out to `region_far`, and the land is worked out a pixel every 8 blocks, as tunks at full detail would have it.
It writes `regions_height`, `regions_biome`, `regions_lod` (each region's `SimulationLod`, white in full), `regions_plan`
(towns, mountains, dungeons and roads) and `regions.tsv` (a row a region: its lod and what was placed in it), and the
tables above.

The run ends with the roads summed up ([roads.c](../../bsh/tools/maps/roads.c)): blocks over water and dammed, filled
and cut, over a tunnel or a mouth, the biggest step, and the pieces the roads are in with the towns on the biggest. It
draws the six roads farthest off their ground from the side: deck orange, ground brown, water blue, a fill yellow (teal
in water), what a cut took pink, tunnels dark. Roads of nodes outside the 9 regions that reach in aren't listed.

- A world of its own, no player and no game: a realm and terrain made from the menus, a stream point in the middle of
  region 0, 0, streamed far 68 (streaming is a circle, 68 reaches the 9 regions' corners).
- Tunks only by default (`zox_terrain_no_chunks`): their maps, the regions' towns and the towns' roads generate, no
  chunks, no meshes.
- The same seed draws the same images, byte for byte: compare a change's maps before and after.
- Game flags: `--maps`, `--maps-chunks`, `--maps-regions <n>`, `--maps-slice <x,z,x,z>`, `--maps-seed <n>`, `--maps-out <folder>` ([commands.md](commands.md)).
- Code: [towns/dbg/maps_dump.c](../../src/towns/dbg/maps_dump.c).

### Its numbers

```bash
bash bsh/tool.sh maps --stats          # the last dump (under 1s), printed at the end of a dump too
bash bsh/tool.sh maps --stats out/a    # another folder
```

What the land is, from the files a dump left ([stats.c](../../bsh/tools/maps/stats.c)), kept there as `stats.tsv`:

- **repeats**: each map moved along itself, along x then z. `!!` where it lines up again, else where it's likest (0% is
  what chance gives). Only repeats shorter than 7/8 of the map can be seen, so look with `--regions 8`.
- each map: the share of each name in its legend. One of values (heights) has a histogram, others their patches: how far
  across the patch a place is in, and how far a straight walk goes before it changes.
- towns: how many, how far to the nearest other, and from the start (the middle of region 0, 0) to the nearest
- roads: their length, the share over water or a dip (a bridge or a causeway) and deep under the land (a tunnel or a
  cutting). Where tunks were drawn, how much of that is open under it or roofed.

Any `.bmp` the dump saved is read. One with no rows in `legend.tsv` is read by its colours, or its brightness past 32;
`maps_legend_row` ([maps_legend.c](../../src/towns/dbg/maps_legend.c)) names a new map's.

### Two dumps

```bash
bash bsh/tool.sh maps --compare tst/before tst/after      # two folders (5s for 1536 x 1536), into tst/maps_compare
```

What a change did ([compare.c](../../bsh/tools/maps/compare.c)): the share of each map that changed, `changed_<map>.png`
and the numbers of both side by side. The old map is dimmed under it. Heights are red where they rose and blue where
they fell, other maps are in their new colours (magenta where those are too dark to see).

### Many seeds

```bash
bash bsh/tool.sh maps --seeds 1-12                  # 5 x 5 regions each (~3.5s a seed, four at once), into tst/maps_seeds
bash bsh/tool.sh maps --seeds 7,42 --show height    # these seeds, other maps than biome,plan
```

`sheet.png` has each seed's maps under its numbers, `sheet.tsv` the numbers ([sheet.c](../../bsh/tools/maps/sheet.c)).
Odd worlds are named in orange: mostly sea, one biome, no town near the start, repeats. A seed's whole dump is kept in a
folder of its number, for `--stats` or `--compare`.

### From the side

```bash
bash bsh/tool.sh maps --slice -500,140,500,140      # from one point (x,z) to another (~45s for 1000 blocks), into tst/maps_slice
```

`slice.png` is what the chunks along a line really hold ([maps_slice.c](../../src/towns/dbg/maps_slice.c) reads them,
[slice.c](../../bsh/tools/maps/slice.c) draws them): blocks in their own colours, roads orange, caves dark, dungeon rooms
violet. The white line is the land before anything was built, bluer sky under it was dug out. What the line meets is named
over it and listed with its place: towns, roads, bridges (open under the road), tunnels (blocks over it), dungeons, caves,
water. The planned roads of a dump are drawn in the same view by `--side <road>`.

### What generation costs

```bash
zox_maps_out=tst/before bash bsh/tool.sh maps --slice 100,440,420,440    # each commit's dump, chunks' steps too (~12s)
zox_maps_out=tst/after bash bsh/tool.sh maps --slice 100,440,420,440
bash bsh/tool.sh maps --compare tst/before tst/after                     # their costs side by side
```

Every dump leaves what its steps took, at the end of its numbers: how many regions, tunks and chunks were made (at each
lod), each step's cpu time over every thread, and that for each one made. `cost.tsv` and `made.tsv` hold them, from the
profiler's spans ([maps_cost.c](../../src/towns/dbg/maps_cost.c)). A slice is the quick one with chunks, all at full
detail; a whole dump has every lod, `--full` all at the finest. The same build differs by about a tenth from run to run.
A step's time isn't split by lod: its system's span is only its whole.

## dungeon_map: dungeon layouts as an image

```bash
bash bsh/tools/dungeon_map.sh              # seeds 666 to 681 (~1s after the build)
bash bsh/tools/dungeon_map.sh --seed 42    # others
bash bsh/tools/dungeon_map.sh --nobuild    # the last build
```

`tst/dungeons/layouts.png`: 4 x 4 layouts, each zone sized by its seed (48 to 128 blocks a side, the spawner's range),
2 pixels a block, x right and z down, seen through the floor's first air layer. Each block is drawn as chunks carve it
(`dungeon_voxel_at`). Blue steps brighten toward the surface, shaft openings are red, and the placement zone is
outlined in yellow. The exits use a synthetic flat surface. The log lists each layout's rooms, corridors, loops
and exit type.

- Pure: the layout from its seed alone, no world, written at boot, then the game quits; png from graphics' own writer.
- The same seed draws the same image: compare a change to the generator before and after.
- Game flags: `--dungeon-map`, `--dungeon-seed <n>`, `--dungeon-out <folder>` ([commands.md](commands.md)).
- Code: [dungeons/dbg/map.c](../../src/dungeons/dbg/map.c), the module: [dungeons.md](../modules/dungeons.md).

## view_cave: a cave's mouth and its tunnel

`bash bsh/tools/view_cave.sh` (`zox_tst_seed=<n>` for one world) stands the player in front of the nearest cave mouth,
then inside its tunnel with glow stones set in its walls. It saves `cave_mouth.png` and `cave_tunnel.png` under
`tst/cave/caves/cave_view/`. Tool `cave_view` ([zoxel/src/world/tst/caves](https://github.com/deus0/zoxel/blob/master/src/world/tst/caves/view.c)).

## view_blocks: every block kind's vox

`bash bsh/tool.sh view_blocks` (one kind: `zox_tst_block=dirt bash bsh/tool.sh view_blocks`): each block kind's vox,
made by its node graph (models/ins/block_graphs.c), drawn by the game. A screenshot a kind,
`tst/debug/block_views/<kind>.png`, and all of them on one sheet, `blocks.png`. A shot is a grid of 12 views: a row a
depth (4, 5, 6: 16, 32, 64 voxels a side), a column an angle (4 corners, from above), a label in each view's bottom
right naming its kind and depth. `--grid` draws a grid round each, a cell a block, its size in blocks beside its depth. The kinds are tst block_vox_graphs'. Tool `block_views`
([src/debug/dbg](../../src/debug/dbg/block_views.c)), the graphs: [block_vox_nodes.md](../plans/block_vox_nodes.md).

## play_clip: the same play every time, as a clip

```bash
bash bsh/tool.sh play_clip gam/zixel/dbg/moves.txt --game zixel      # out/clips/moves.mp4, moves_strip.png
```

The [control pipe's](../howto/playtest.md) lines from a file, played by a clock of 60 frames a second whatever the machine takes: the same seed
and moves is the same run. Record one before a change to how something moves and one after it, then compare the strips (a picture every 6
frames, 10 a second) before the clips. `--nobuild` when only a graph's file changed, it isn't in the build. Without ffmpeg it keeps the gif, its
strip made by `python bsh/tools/gif_frames.py <gif> <out.png> <columns> <frame>.. | every <n>`, which puts any frames of a gif side by side.

## metrics: what tests measure, before and after

```bash
bash bsh/tool.sh metrics zeland_feel zeland_feel_slopes --game zeland --as before
bash bsh/tool.sh metrics zeland_feel zeland_feel_slopes --game zeland --against before     # changed lines, each number before>now
```

Runs tests and keeps the `[metric]` lines they log in `out/metrics/<name>/`, and a table of every frame (`<test>.csv`) where a test writes one. For tuning how
something moves: a check says it's within its limits, this says what a setting did to every number.

### Working on how a character moves

1. **Measure**: keep the numbers first (`metrics --as before`), and a clip (`play_clip`). What feels wrong should show in one of them, else measure that too
2. **Change** one thing and compare: `metrics --against before`, the clips' strips
3. **At 60, 30 and 15 frames a second**: a feel that's a frame rate's isn't one. Tests step by a fixed time (`zox_tst_step`)
4. **On more than one world**: `zox_tst_seed=<n>` before the command. One seed passes by luck, a boulder or a crease in the land shows on another
5. **A jump in a trace** isn't always one in the game: a test that skips frames (waiting for the ground) hides what happened in them
6. **Play it.** Numbers say it's steady, not that it's fun

## view_texture, view_texture_graph: a texture and what's wrong with it

```bash
bash bsh/tool.sh view_texture grass,my_tile.graph       # by its name in the game, or a file
bash bsh/tool.sh view_texture_graph grass               # its nodes, pins and links as the editor draws them
```

`out/view_texture/<name>.png`, enlarged with hard pixels, drawn on the cpu. Its rows: other seeds, other realms' colours, then for a tile its
looks by its open sides, an island of it and more of it beside itself, and for one with flows a row of frames each, `<name>_<flow>.gif` too.
`--game` for another game's, `--seed`, `--out`. It fails when there's a fault, said in words: nothing drawn, a line that changes nothing in any seed or frame, a tile
that doesn't meet itself, a picture that touches its frame. How to write one: [textures](../patterns/textures.md).
Code: [textures/dbg/sheet.c](../../src/textures/dbg/sheet.c).

## view_forest: a world's trees

`bash bsh/tools/view_forest.sh --gpu --vulkan --release` finds the wood nearest the player and saves four pictures under
`tst/forest/`: from the ground, from above, under a tree, and one near a town. Then it times standing in the wood and walking
through it: fps, lowest low, draws, triangles, memory, and how long the world took to load. `zox_tst_seed=<n>` for another
world (666), `zox_tst_block_trees=1` for the same land with trees of whole blocks.

## view_realm_blocks: a realm's blocks or items

```bash
bash bsh/tool.sh view_realm_blocks                              # the ground's, from 4 realms
bash bsh/tool.sh view_realm_blocks all --realms 4               # every block, a picture a realm
bash bsh/tool.sh view_realm_blocks "crate,block_dirt_2,snow"    # these, a second of a name by its ID
bash bsh/tool.sh view_realm_blocks items --out out/items        # its items, into another folder
```

Each block as the game generates it, in its realm's colours, from a corner so three sides show, labelled with its name and
its realm's seed. Use it after a change to a block's graph, a motif or the colours: the shapes of a kind should stay the
same down the realms, the colours change ([blocks.md](../design/blocks.md)). Seeds are 1 to `--realms`, so a picture before
and one after a change compare.

- Writes `realm_<seed>.png`, 7 a row, into `tst/realm_blocks`, and `realms.png` with all of them when each is one row
- `--grid`: a grid round each, a cell a block, and its size in blocks on its label
- About 20 seconds a realm for all, `--nobuild` for the last build
- The game does it, hidden, with `--blocks` ([src/debug/dbg](../../src/debug/dbg/realm_blocks.c)) and quits

## view_model: any model, lit, turning or as a shape

```bash
bash bsh/tool.sh view_model my_body.graph                       # out/view_model/my_body_<angle>.png, four sides on a backdrop
bash bsh/tool.sh view_model stool cookie bob.vox --look dark --sheet --name three       # a block, an item and a file, a row each in one picture
bash bsh/tool.sh view_model my_body.graph --post                # to show it: a turn of 8 seconds and stills 2160 high
bash bsh/tool.sh view_model my_body.graph --part upper_arm:left  # one part of it, made alone where it is on the body
bash bsh/tool.sh view_model my_body.graph --silhouette --try "shoulders 1.2 1.4 1.6"    # its shape in black, a row a value
```

For how a thing looks and whether its shape reads. Its faults are [view_block's](#view_block-and-view_item-one-block-or-item-and-its-faults).

- `--over mesh.obj --spot chest,0.74,0.16,0` measures the surface itself at a spot, which an outline can't: its name, the height it looks at, how high the view is (both of the
  model's height) and the angle, as many as you like. A picture each of ours, the mesh, and ours in blue where it comes out too far, orange where too little, white where it's right,
  then in red where it faces another way: light shows that, so it's where one form goes wrongly into the next.
  With it a grid of how much, in hundredths of the height, and how much of the spot is within half of one and faces within 10 degrees
- A mesh (`.obj`, y up, its front to +z) is drawn in the same light and as high as a person's graph (`--tall 0.868` of the cube). Beside graphs one camera sees them all, so they line up
- `--color e8ccbc` gives a mesh that colour, so skin is held against skin. Layers side by side are best in their own colours (red muscle, yellow fat), a single form in `--grey`
- A `.graph` or `.vox` file, or the name of a block or item, whose graph `view_block --write` gives. A name's game may need a build first, a file never does
- Looks: `studio` (the plain one), `--look dark`, `--grey` for its form with no colours, `--smooth` for its surface as marching cubes would make it, with no steps, `--look groups` for a body's muscles and fat each in a colour of its own, by the `group` of its strands and pads, `--silhouette`
- All of a model fits its picture. To compare sizes give one `--camera <middle>,<high>,<down>`, of the model's cube and degrees
- `--layers` makes one film of its files, bones to skin say, each growing over the last from the feet up as it turns, its `--label` in a corner. `--depth 6,7,8` is then one a layer
- `--over my.obj` lays a mesh over the model, both see through, and says how wide and deep each is by height, to find what is off in a shape
- `--silhouette --over my.obj` lays the two in flat colour on each other from each side: black where both are, ours blue, the mesh orange. It says how much is the same, how far apart
  the edges are, and how wide neck, waist, hips, thigh, knee, calf and ankle are and how high, on both. The first thing to look at when a body is off
- `--sheet` puts the views in one picture, `--label` names a row, `--lines 0.25,50,cm` draws a line each quarter of the cube with its name
- `--depth` 7 unless said (9 at most), `--turn <seconds>,<fps>`, `--size`, `--angles`, `--backdrop`, `--color` for a block's fill. All of them: the tool with no words
- The cpu draws it, with no window: each voxel's light is by the slope of what's round it, shadows and the darker hollows by rays through the voxels
- A character put together of parts isn't one model, so it isn't drawn here: `view_character`

Code: [models/dbg/picture.c](../../src/models/dbg/picture.c), picture_lit.c the light, picture_smooth.c the surface without steps.

## view_body: a body's layers, its outline and how near it is to a mesh

```bash
bash bsh/tool.sh view_body eve.graph                            # out/view_body/eve_layers.png: bones, muscles, fat and skin across, four sides down
bash bsh/tool.sh view_body eve.graph --over woman.obj --pose "arms_out=47 elbow_bend=4"     # the mesh beside them, the outline and the score too
bash bsh/tool.sh view_body eve.graph --over woman.obj --only score
bash bsh/tool.sh view_body eve.graph --over woman.obj --only edges --angles 0,90 --depth 9      # where her edges are, up her height
bash bsh/tool.sh view_body adam.graph --over woman.obj --only quality   # how clean his form is, beside a sculpt that is: they needn't be alike
bash bsh/tool.sh view_body eve.graph --only turn --wear shirt.graph --wear hair_long.graph      # eve_turn.mp4: bones, muscles, fat, skin, shirt and hair as it turns, coarse to fine
bash bsh/tool.sh view_body eve.graph --only turn --wear hair_long.graph --each --voxels --depth 5,6,7,8   # eve_turn_5.mp4 to eve_turn_8.mp4, a film a depth
bash bsh/tool.sh view_body eve.graph --only turn --wear hair_long.graph --bust --depth 8    # eve_bust.mp4: her head, neck and the tops of her shoulders, as a sculpt is shown
bash bsh/tool.sh view_body eve.graph --only turn --depth 9 --wear eve_turn.voxels      # her layers, then the body the game dressed
```

The one to run after every change to a person, before and after. It draws with [view_model](#view_model-any-model-lit-turning-or-as-a-shape), each part at once, about half a minute for all of it.

- **Layers**: the first wrong one is the one to fix, not the one over it. The first three files a body's graph runs are its bones, muscles and fat, and each picture is all of it up to there
- **Outline**: flat, black where both are, blue where ours sticks out, orange where the mesh does. Orange on both sides of a corner says the slope next to it is too thin, not that the corner is too big.
  With it how wide neck, waist, hips, thigh, knee, calf and ankle are on both, and how high
- **Edges**: `from 90 at 42, left 0.7 -0.1, right 7.2 -0.2, gap 0.0 +0.0`: 42 hundredths up, how far each edge is from the middle, then how far it sticks out past the mesh's (+) or falls short (-).
  From 90 its front is on the right. For a line that doesn't flow: read a column downwards. A run of + next to a run of - is a curve that turns too soon, + on one side and - on the other the
  whole length is a bone in the wrong place, and the same size of both higher up is a form that sits too high. `--depth 9` tells 0.2 apart, 8 only 0.4
- **Score**: a line a side, how far off its surface is, how much of it is in place and how much faces the same way. Arms, hands and feet hardly count in it, so look at those.
  It lines both up by their depth, so a longer foot moves the front's and the back's scores against each other: read the four sides together
- **Quality**: how clean a form is, not how near. Both bodies are measured by themselves and alike, so a good sculpt of any shape says what clean is. From feet to chin, arms left out, a line a side and one of all:
  - *turns away*: how far each place turns away from the middle of those on both sides of it, degrees. A ball or a round limb is 0. *Lumps* is how much of it does by more than 4. Red in `<body>_quality.png`:
    a thin line down a limb is a seam between two muscles, a line across it a form that ends at once, a patch a real form (a chest, a seat), which the mesh has too
  - *bends*: how often an outline changes the way it bends, and *bent* how far it turns in all, degrees. A dot each. Few and long curves read as one line. Judge by *bent*, as the number of bends goes by small ones too
  - at depth 8 the anime reference has 20 in a hundred lumps, a skin that settles nowhere 44. Each is measured by its own voxels, so the mesh's numbers are the same whatever it's beside.
    Compare two runs only at one `--depth` and `--size`: 9 shows seams that 8 is too coarse for
  - *arms*: they're left out of all that, so they have a line of their own: how thick the thinnest place over the hand is, beside the mesh's, and how thick each 4 hundredths up from the fingertips.
    `!! one of its is broken` is a wrist or a finger row worn right through. They're to be held away from the trunk (`--pose`), else it says they aren't apart
- `--pose` sets pins of its bones for the picture, so both stand alike. The files stay as they are
- **Turn**: a film of how a body is made. It turns as its muscles, fat and skin come over its bones, then what it wears, a layer a `--wear`, each named in a corner with its depth. Put clothes before hair. The clothes of the game are made round
  the body that wears them, so a graph has none to add: `view_character eve --turn 2,30` writes the body the game dressed as `eve_turn.voxels`, and `--wear` takes that as the last layer.
  Each layer is finer than the one before (`--depth 6,7,8`, the last for those after). `--each` makes a film a depth instead, all layers at that one. `--voxels` shows it as the game has it. A turn at depth 8 takes some minutes, as every part of the film grows its own
- `--skin e8ccbc` for the clay's colour, on both. `--depth`, `--angles`, `--size`, `--camera` and `--tall` as view_model has them

A place of it close up: `view_model --over --spot`. Several values of a pin: `view_model --silhouette --try`. How to go about it: [character_art.md](../design/character_art.md).

## view_block and view_item: one block or item and its faults

```bash
bash bsh/tool.sh view_block stool                               # by its name in a realm
bash bsh/tool.sh view_block my_jar.graph,"clay pot"             # a file anywhere, several with commas between
bash bsh/tool.sh view_block crate --write out/crate.graph       # its graph as a file in the short form, made in code or not
bash bsh/tool.sh view_block_graph stool                         # its graph as the editor draws it, a picture by each step
bash bsh/tool.sh view_item cookie                               # an item, view_item_graph its graph
```

A sheet each, `<name>.png`: from four corners and below, its sides and top, three in a row on a floor and three other seeds. An item has its
icon in place of the floor. Its graph is `<name>_graph.png`. They go in `out/view_block` and `out/view_item`, or `--out <folder>`. Larger, lit and
turning: [view_model](#view_model-any-model-lit-turning-or-as-a-shape).

What's wrong is said in a line each and the tool fails, so a script can ask it. A line the reader refused is `<file>:<line>`
([short form](../io/nodes.md#short-form)), the rest is looked for in the voxels each node leaves:

| Fault | Of |
| --- | --- |
| a box goes past the cube | blocks |
| a node changes nothing, or later ones draw over all of it | both |
| a colour never used | both |
| bits that touch nothing | both, an item is one piece |
| a hole, an inside seen through a gap under 2 wide | blocks |
| too many faces, 13000 a cube (a crate has the most of any block, 10752) | blocks |
| other seeds give the same voxels | blocks |
| a blank icon | items, by their name |

- Its last line has its nodes, colours, voxels, faces and a hash of its voxels: the same hash, the same block
- `--seed <n>` is the realm its colours and seed are from, 1 without
- 10 to 15 seconds for one and about 7 more for each after, no build unless code changed. An item by its name makes a whole realm first
- The game does it, hidden, with `--model-sheet` ([model_sheet.c](../../src/debug/dbg/model_sheet.c), [graph_faults.c](../../src/debug/dbg/graph_faults.c)) and
  quits. A graph's picture is [nodegraph](#nodegraph)'s

## block_shot: blocks in a world

```bash
bash bsh/tool.sh block_shot stalks,debris --seed 7      # out/block_shot and seed 1 unless told
bash bsh/tool.sh block_shot chest,door --use            # used, as a player does: before, half way and after
```

A patch of the named blocks, taken in turn, on a floor over the player in the world's own light, as `<seed>_<names>.png`.
Use it to see how blocks look together, or how many of one differ ([blocks.md](../design/blocks.md#variety)). The game's
`--block-shot` ([src/vodes/dbg](../../src/vodes/dbg/block_shot.c)), drawn in software.

## model_slices: a model's inside

```bash
bash bsh/tool.sh model_slices                                   # the names there are to choose from
bash bsh/tool.sh model_slices "head,thigh,grass.3" --axis x     # these, the third of the grass's group, cut along x
bash bsh/tool.sh model_slices "head,bookshelf" --res 5          # all three axes, a Block Res finer
```

Each model of a realm (a body part, an item, a block) cut into its slices, as `<seed>_<name>_<axis>.png` in `out/model_slices`.
Use it to look for hollows, gaps and thin walls that can't be seen from outside.

- A cell a slice with its place along the axis over it, at the model's full depth: 16, 32 or 64 of them
- A voxel is a flat square of its palette colour, magenta if it has none. Air is a fine checker, so a dark or a grey voxel
  isn't taken for it: look at 64 slices at full size, shrunk the checker blurs to a grey
- Seen from the axis' high end: `x` has y up and z to the left, `y` has x right and z down, `z` has x right and y up
- Two things of one name (a chest is a block and a body part) are listed apart, the second by its ID (`block_chest`)
- `--seed <n>` for another realm. About 10 seconds, over a minute at `--res 6`
- Written from the voxels, nothing's drawn on the gpu: the game's `--model-slices`
  ([src/models/dbg](../../src/models/dbg/slices.c), test model_slices)

## block_cuts: where a block is cut to a smaller number

```sh
bash bsh/tool.sh block_cuts           # cube's, about 25 seconds
bash bsh/tool.sh block_cuts zoxel     # with a game's own code
```

A voxel read from a chunk is a block, an entity ([chunks.md](../modules/chunks.md)). Each place an entity is put in a byte or an int, by the compiler's word:
file, line, what's there, then how many. Tests and `dbg/` too. A cut written out, `(byte) value`, isn't one. `lint_style` finds the
plain ones in a second, this finds one that goes by a parameter or a field too.

## mesh_faces: is every chunk face there

```bash
bash bsh/tool.sh mesh_faces --seed 6 --move
```

Missing, hidden and turned faces of a world as it's really drawn, by chunk: [howto/export.md](../howto/export.md), which also
has `--export` for writing any entities you pick to a file.

## view_smash: smashable blocks being broken

```bash
bash bsh/tool.sh view_smash --seed 7 --out out/seven    # out/smash and seed 1 unless told
```

A realm's first three smashable blocks (`BlockSmash`) on a floor over its player: whole, chips flying, three depths of
cracks, the break, falling, lying, as `<seed>_<picture>.png`. Use it after a change to how blocks smash
([vodes.md](../modules/vodes.md#smashable-blocks)). About a minute, the game's `--smash-view`, drawn in software.

## view_hits: solid blocks placed and hit

```bash
bash bsh/tool.sh view_hits --seed 7 --out out/seven    # out/hits and seed 1 unless told
```

A realm's first three solid blocks on the same floor: placed as a player's, fading in, hit twice, breaking, as
`<seed>_<picture>.png` ([vodes.md](../modules/vodes.md#a-placed-block-fades-in)). The game's `--hit-view`.

## view_turrets: turrets aiming

```bash
bash bsh/tool.sh view_turrets --out out/seven    # out/turrets and seed 1 unless told
```

Three metals of turret on a floor, a wall and a ceiling, a red box their foe going round them: 180 pictures,
`<seed>_frame_<nnn>.png`, a fifteenth of a second apart, and a strip of every twentieth ([turrets.md](../modules/turrets.md)). The
voxels sample's `--turret-view`, about a minute after its build.

## view_music: a realm's songs in the music editor

```bash
bash bsh/tool.sh view_music 7 --out out/seven    # out/music and seed 1 unless told
```

The [music editor](../editor/music.md) on a realm's overworld song at its start, then part way through playing, then on its
towns' zoomed out beside the inspector: `<seed>_1_start.png`, `_2_playing`, `_3_town`. It prints both songs: style, tempo,
mode, notes, length and instruments. Use it after a change to the editor or to the [styles](../modules/audio.md#styles).
About a minute, the game's `--view-music`, drawn in software.

## listen: the sounds of tests

```bash
bash bsh/tool.sh listen                             # the tests with sounds: songs, battles, voices, instruments, jingles
bash bsh/tool.sh listen music_styles music_battle   # out/listen/<test>/*.wav
```

The test runs as ever and also writes what it made, for you to hear. Without the tool no test writes a sound. In a test:
`zox_tst_listen_wav`, and `zox_tst_listening` around work that's only for it
([listen.c](../../src/sounds/tst/listen.c)).

## poly_terrain: a poly terrain's heights as an image

```bash
bash bsh/tools/poly_terrain.sh             # seed 666 (~2s after the build)
bash bsh/tools/poly_terrain.sh --seed 42   # another island
bash bsh/tools/poly_terrain.sh --nobuild   # the last build
```

`tst/poly/views.png`: the island's mesh from 4 sides (yaw 45, 135, 225, 315, as far out as the island is wide), from tst
`poly_views` (`poly_view_1.png` to `_4`, a test build in tst/bin/tst_poly). `tst/poly/heights.png`: the island seen from above, 4 pixels a cell, x right and z down, coloured as the mesh will be
(sand, grass, rock on steep faces, snow on top, `poly_color_at`), lit from the north west, the sea blue over it.

- The map needs no world: the heights are pure (`poly_height_generate`), written at boot and the game quits. The
  views spawn the terrain in the menus, the ui hidden, and move the menu camera round it.
- The same seed draws the same image: compare a change to the generator before and after.
- Game flags: `--poly-map`, `--poly-seed <n>`, `--poly-out <folder>` ([commands.md](commands.md)).
- Code: [terrains/poly/dbg](../../src/terrains/poly/dbg/_.c), the plan: [poly terrains](../plans/poly_terrains.md).

## Town screenshots

`bash bsh/tools/view_town.sh` captures the wall, the town interior, and the surrounding
landscape in `tst/town/aesthetic/`. Pass `--readme` to publish resized screenshots to
`img/` with ImageMagick.

## Particle GIF

`bash bsh/tools/view_particles.sh` records the colored bursts over the player and saves
`tst/particles/particles.gif`. The capture uses tiny, flat terrain with UI and NPCs disabled.
Pass `--readme` to resize and publish it to
`doc/gifs/particles.gif` with ImageMagick. The capture uses its own build and logs through the
test runner. The particles' behaviour is checked by `particle_emit_fade` and the others of the particles module.

## Glow views

Glowing things in the dark through the game's camera, in an all air chunk in the void, four views each as pngs
(`clamp`, `bloom`, `soft_bloom`, `filmic_bloom`, doc/plans/hdr.md):

```bash
bash bsh/tools/view_glow.sh          # a glow stone in a closed brick room (tst glow_views), tst/glow/glow_views/
bash bsh/tools/view_glow.sh --lamp   # a street lamp in a rough stone cave (tst lamp_views), tst/glow/lamp_views/
```

`--vulkan` for the vulkan backend (gpu meshed terrain and models), `--nobuild` to rerun. Both are sealed from the
sky, lit by their glow alone.

## Body and Parts comparison

```bash
bash bsh/tools/body_parts.sh           # seed 666 and the tests' default settings
bash bsh/tools/body_parts.sh --nobuild # reuse the current build
```

Runs `body_views`, then writes `tst/body_views/body_front.png` and a side-by-side
`tst/body_views/body_parts_compare.png` using ImageMagick. The comparison uses the generated character's actual 3D part
positions, not a fixed humanoid layout. The run also saves `parts_actual.png`, `parts_scrolled.png` and `gear_actual.png`
for reviewing the Body hierarchy, mirrored limb icons, empty Gear slots, both scroll extremes and tab visibility.

## Still in bsh, to move here

These look at the game through the test harness (they run a `*_views` test): [next.md](../todo/next.md) has moving them.

| Script | Runs | Saves |
|---|---|---|
| `bsh/tools/body.sh` | tst body_views | the player's character from 4 sides |
| `bsh/tools/ik_poses.sh` | tst ik_poses | its poses by its rig |
| `bsh/tools/walk.sh`, `bsh/tools/punch.sh` | tst walk_views, punch_views | the walk and the punch as gifs |
| `bsh/tools/model.sh` | tst model_views | a realm model from 4 sides |
| `bsh/tools/gpu_lights.sh`, `bsh/tools/gpu_mesh.sh` | tst gpu_light_views, gpu_mesh_views | gpu meshing's views |
| `bsh/tools/compare_backends.sh`, `bsh/tools/compare_meshing.sh` | screenshot tests on both | how alike opengl and vulkan, cpu and gpu meshing draw |
| `bsh/tools/sample_report.sh` | (a ZOX_SAMPLE file) | where slow frames go |
| `bsh/stats/code.sh` | (src) | each module's size |
| `bsh/stats/module.sh` | `_`, `rendering`, `collections` | one module's files, lines, functions, macros, ECS declarations and manual externs |
| `bsh/lint/deps.sh` | `lint_deps` | fails on a new loop of modules that use each other, flags modules that depend on more than 8 others, `--list <module>` what one uses of each, `--save` [the page](../lint/dependencies.md) |
| `bsh/lint/shape.sh` | (src) | long functions, components many modules write, dead code, children in fixed lists: `--list <long, writers, dead, children> [word]`, `--save` [their pages](../lint/_.md) |
| `bsh/lint/nodes.sh` | (src) | nodegraph code: pins with a tag of their own, chains of kinds, settings not in pins, words that do not fit: `--list [word]`, `--save` [the page](../lint/nodes.md) |
| `bsh/lint/fields.sh` | (src) | components with more than one variable: `--list [word]`, `--save` [the page](../lint/fields.md) |
| `bsh/lint/components.sh` | (src) | modules that declare many components, words their values share: `--list [word]`, `--save` [the page](../lint/components.md) |
| `bsh/lint/modules.sh` | (src) | functions that could be private, names only another module uses, systems that ask for many components: `--list <private, moved, wide> [word]`, `--save` [the page](../lint/modules.md) |
| `bsh/lint/summary.sh` | (src) | every list of `doc/lint` written again, and [the page](../lint/_.md) of how many there are of each |
| `bsh/stats/zox.sh` | none | the whole C/H codebase, with per-module rows and totals |
| `bsh/tools/flyby.sh` | tst lod_flyby | a camera flying the terrain (`flyby.gif`) over a magenta background, its frames' blinks, holes and light pops, the worst as pngs. Frames are read back late, not stalling the game (`--release` for its real speed). Holes: `zox_tst_flyby_pitch=40 zox_tst_flyby_altitude=48 zox_tst_flyby_speed=1 bash bsh/tools/flyby.sh --vulkan --gpu --release`. A tool (`zox_tst_set_tool`), in no suite |
| `bsh/tools/holes.sh` | (a flyby's gif, or a video) | holes counted by a script, not looked at: one-frame magenta away from the background (a chunk blinking out), and magenta not joined to the background past the land (a chunk missing for long); the worst frame as a png. It found the fades' chunk blinks (`--nofades` to compare) |
| `bsh/tools/blinks.sh` | (a gif or video held still: a game left standing still, or a flyby with `zox_tst_flyby_hold=10 zox_tst_flyby_speed=0`) | flicker counted by a script, any colour: a pixel that changes for one frame and comes back; the worst frame as a png with its blinks magenta. It found the house blinking out standing still (the culling race) |
| `tst occlusion_count` | `--vulkan --gpu --release --far 16 --vertical 3`, `zox_tst_occlusion_up` | of the chunks in view, how many a flood through their air and 9 rays a chunk would hide (and their drawn indices), at the spawn and above it; a dense ray grid counts the rays' holes (doc/plans/occlusion_culling.md step 0) |
