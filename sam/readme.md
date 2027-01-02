# Samples

Small programs to learn the engine from, and to try things in while working on it. Each is one file, read from top to
bottom, with what it shows at its end. They are in a folder for each subject, in reading order here: basics first, then one
subject at a time, and those to play are in games. One is named by its last folder: `bash bsh/sample.sh button` runs ui/button.

| Sample | What it shows |
|---|---|
| **basics** | |
| [hello](basics/hello/_.c) | an entity, a component and a system that logs |
| [systems](basics/systems/_.c) | tags, a query, a phase, moving over time, an observer |
| [parents](basics/parents/_.c) | a small cube is the child of a big one that turns, and is carried round with it |
| [queries](basics/queries/_.c) | finding and counting the entities that have a component, outside a system |
| [optional](basics/optional/_.c) | one query for entities that may or may not have a component, its pointer NULL without it |
| [events](basics/events/_.c) | a tag as an event: a system adds it, an observer answers it, the owner removes it |
| [changes](basics/changes/_.c) | an observer that runs when a component is set, and the write that is silent |
| [prefabs](basics/prefabs/_.c) | many entities from one prefab, and a variant of it |
| [links](basics/links/_.c) | one entity points at another, and is told when the other is deleted |
| [states](basics/states/_.c) | what a thing is doing as a tag, a system for the tag and one for its lack |
| [timing](basics/timing/_.c) | a timer that ticks every second, and a fuse that deletes its entity after a few |
| [spawning](basics/spawning/_.c) | many entities spawned over time one by one, each deleting itself after a while |
| [batch_spawning](basics/batch_spawning/_.c) | hundreds of entities made in one go, all the spawners' together |
| [array](basics/array/_.c) | a component of your own that holds a list, a path of points walked over and over |
| **rendering** | |
| [cube](rendering/cube/_.c) | the player's camera, the sun and a lit mesh that turns |
| [light](rendering/light/_.c) | the sun as a direction, swung round two cubes so their lit and dark sides move |
| [camera](rendering/camera/_.c) | the player's camera circling a cube, placed and turned to face it each frame |
| [many](rendering/many/_.c) | one mesh drawn many times, each copy an entity with a place and a link to the mesh |
| [lines](rendering/lines/_.c) | lines from point to point, some for ever and some that fade, drawn by a sweeping hand |
| [particles](rendering/particles/_.c) | rings of cubes thrown up by a fountain, a batch each, pulled down by their own gravity and fading |
| **ui** | |
| [button](ui/button/_.c) | a window with a label, and a button that changes it |
| [controls](ui/controls/_.c) | a toggle and a slider in a window, each writing its value to a label |
| [tooltip](ui/tooltip/_.c) | a line of text that follows the pointer over a button, from the text the button holds |
| **nodes** | |
| [texture](nodes/texture/_.c) | a texture drawn by a node graph built in code, shown on a turning cube |
| [model](nodes/model/_.c) | a voxel model made by a node graph of a size, colours and filled shapes, shown turning |
| [crates](nodes/crates/_.c) | a block's graph made in code, its planks in a loop, and three crates of it, each its own seed's |
| [stool](nodes/stool/_.c) | a block's graph written by hand in a file beside it, a line a node, shown turning |
| [pins](nodes/pins/_.c) | a node's pin wired to a variable, the texture's own value of it changed each second and the graph run again |
| [file](nodes/file/_.c) | a graph saved to a file, deleted and loaded back, drawing the same texture |
| [turntable](nodes/turntable/_.c) | a model of the builder's lines on a floor, the view going round it. Its file saved, it's made again. `--model "fountain spouts=12"` |
| [sound](nodes/sound/_.c) | a ping made by a sound graph, played on an input action of its own, a key bound to it |
| [synth](nodes/synth/_.c) | a synth's sound graph built a part at a time in code, each press plays it with one part more |
| **levels** | |
| [graybox](levels/graybox/_.c) | a level of plain boxes with no terrain: walls, a ramp, a step, crates |
| [lift](levels/lift/_.c) | a level with a ledge and a solid box that rises and falls, a walker rides it up |
| [door](levels/door/_.c) | a door that lifts while the walker stands on the pad under it, found by a query inside a system |
| [stones](levels/stones/_.c) | stepping stones that rise and fall one after the other, crossed on foot |
| [builds](levels/builds/_.c) | a concrete wall, a house and a row of arches, each built by a graph in a file beside it |
| **physics** | |
| [fall](physics/fall/_.c) | two boxes fall under gravity, one through air that slows it |
| [push](physics/push/_.c) | the same push on two boxes, one in the air and one on the ground that stops it sooner |
| **parts** | |
| [humanoid](parts/humanoid/_.c) | a person built from a table of parts and a table of joints |
| **terrain** | |
| [voxels](terrain/voxels/_.c) | a realm's blocks and biomes, its land streamed round a free camera |
| **games** | to play |
| [platformer](games/platformer/_.c) | a side on 2D land of tiles, walked and jumped |
| [topdown](games/topdown/_.c) | a 2D land seen from above, a villager on it |
| [thirdperson](games/thirdperson/_.c) | a body on smooth land, a camera that turns round it |
| [firstperson](games/firstperson/_.c) | a land of blocks walked in first person |
| [firstperson_smooth](games/firstperson_smooth/_.c) | the smooth land walked in first person |
| [menu](games/menu/_.c) | a whole game: a start screen, a main menu with options and saves, a land behind New Game |
| [text](games/text/_.c) | a game told and played in text, on a screen or in a terminal |

What they look like:

| [<img src="../img/samples/platformer.gif" width="270" alt="platformer">](games/platformer/_.c) | [<img src="../img/samples/topdown.gif" width="270" alt="topdown">](games/topdown/_.c) | [<img src="../img/samples/thirdperson.gif" width="270" alt="thirdperson">](games/thirdperson/_.c) |
| :---: | :---: | :---: |
| [platformer](games/platformer/_.c) | [topdown](games/topdown/_.c) | [thirdperson](games/thirdperson/_.c) |
| [<img src="../img/samples/firstperson.gif" width="270" alt="firstperson">](games/firstperson/_.c) | [<img src="../img/samples/firstperson_smooth.gif" width="270" alt="firstperson_smooth">](games/firstperson_smooth/_.c) | [<img src="../img/samples/graybox.gif" width="270" alt="graybox">](levels/graybox/_.c) |
| [firstperson](games/firstperson/_.c) | [firstperson_smooth](games/firstperson_smooth/_.c) | [graybox](levels/graybox/_.c) |
| [<img src="../img/samples/cube.gif" width="270" alt="cube">](rendering/cube/_.c) | [<img src="../img/samples/button.gif" width="270" alt="button">](ui/button/_.c) | [<img src="../img/samples/voxels.gif" width="270" alt="voxels">](terrain/voxels/_.c) |
| [cube](rendering/cube/_.c) | [button](ui/button/_.c) | [voxels](terrain/voxels/_.c) |
| [<img src="../img/samples/menu.gif" width="270" alt="menu">](games/menu/_.c) | [<img src="../img/samples/fall.gif" width="270" alt="fall">](physics/fall/_.c) | [<img src="../img/samples/parents.gif" width="270" alt="parents">](basics/parents/_.c) |
| [menu](games/menu/_.c) | [fall](physics/fall/_.c) | [parents](basics/parents/_.c) |
| [<img src="../img/samples/humanoid.gif" width="270" alt="humanoid">](parts/humanoid/_.c) | [<img src="../img/samples/light.gif" width="270" alt="light">](rendering/light/_.c) | [<img src="../img/samples/camera.gif" width="270" alt="camera">](rendering/camera/_.c) |
| [humanoid](parts/humanoid/_.c) | [light](rendering/light/_.c) | [camera](rendering/camera/_.c) |
| [<img src="../img/samples/many.gif" width="270" alt="many">](rendering/many/_.c) | [<img src="../img/samples/lines.gif" width="270" alt="lines">](rendering/lines/_.c) | [<img src="../img/samples/particles.gif" width="270" alt="particles">](rendering/particles/_.c) |
| [many](rendering/many/_.c) | [lines](rendering/lines/_.c) | [particles](rendering/particles/_.c) |
| [<img src="../img/samples/push.gif" width="270" alt="push">](physics/push/_.c) | [<img src="../img/samples/texture.gif" width="270" alt="texture">](nodes/texture/_.c) | [<img src="../img/samples/model.gif" width="270" alt="model">](nodes/model/_.c) |
| [push](physics/push/_.c) | [texture](nodes/texture/_.c) | [model](nodes/model/_.c) |
| [<img src="../img/samples/pins.gif" width="270" alt="pins">](nodes/pins/_.c) | [<img src="../img/samples/file.gif" width="270" alt="file">](nodes/file/_.c) | [<img src="../img/samples/lift.gif" width="270" alt="lift">](levels/lift/_.c) |
| [pins](nodes/pins/_.c) | [file](nodes/file/_.c) | [lift](levels/lift/_.c) |
| [<img src="../img/samples/door.gif" width="270" alt="door">](levels/door/_.c) | [<img src="../img/samples/stones.gif" width="270" alt="stones">](levels/stones/_.c) | [<img src="../img/samples/crates.gif" width="270" alt="crates">](nodes/crates/_.c) |
| [door](levels/door/_.c) | [stones](levels/stones/_.c) | [crates](nodes/crates/_.c) |
| [<img src="../img/samples/stool.gif" width="270" alt="stool">](nodes/stool/_.c) | | |
| [stool](nodes/stool/_.c) | | |

## Run one

Set up as in [onboarding](../doc/howto/onboarding.md), then:

```bash
bash bsh/sample.sh          # pick one from a list
bash bsh/sample.sh hello
```

That is `bash bsh/build.sh hello --logs --run`: `--logs` prints what it logs. A sample builds as a game does: the build
links it into `gam/`, so all that takes a game's name takes a sample's. Every module of the engine is built in, what a
sample doesn't use does nothing.

`bash bsh/tests/samples.sh` builds and starts each of them, as every push does.

## Begin a game from one

[How to make a game](../doc/howto/game.md) copies one into a project of its own.

## Add one

[How to write a sample](../doc/howto/samples.md).
