# Samples

Small programs to learn the engine from, and to try things in while working on it. Each is one file, read from top to
bottom, with what it shows at its end. They are in a folder for
each subject, in reading order here, and those to play are in games. One is named by its last folder: `bash bsh/sample.sh button` runs ui/button.

| Sample | What it shows |
|---|---|
| **core** | |
| [hello](core/hello/_.c) | an entity, a component and a system that logs |
| [systems](core/systems/_.c) | tags, a query, a phase, moving over time, an observer |
| [links](core/links/_.c) | one entity points at another, and is told when the other is deleted |
| [parents](core/parents/_.c) | a small cube is the child of a big one that turns, and is carried round with it |
| [timing](core/timing/_.c) | a timer that ticks every second, and a fuse that deletes its entity after a few |
| **rendering** | |
| [cube](rendering/cube/_.c) | the player's camera, the sun and a lit mesh that turns |
| **ui** | |
| [button](ui/button/_.c) | a window with a label, and a button that changes it |
| **parts** | |
| [humanoid](parts/humanoid/_.c) | a person built from a table of parts and a table of joints |
| **physics** | |
| [fall](physics/fall/_.c) | two boxes fall under gravity, one through air that slows it |
| **terrain** | |
| [voxels](terrain/voxels/_.c) | a realm's blocks and biomes, its land streamed round a free camera |
| **games** | to play |
| [platformer](games/platformer/_.c) | a side on 2D land of tiles, walked and jumped |
| [topdown](games/topdown/_.c) | a 2D land seen from above, a villager on it |
| [thirdperson](games/thirdperson/_.c) | a body on smooth land, a camera that turns round it |
| [firstperson](games/firstperson/_.c) | a land of blocks walked in first person |
| [firstperson_smooth](games/firstperson_smooth/_.c) | the smooth land walked in first person |
| [graybox](games/graybox/_.c) | a level of plain boxes with no terrain: walls, a ramp, a step, crates |
| [menu](games/menu/_.c) | a whole game: a start screen, a main menu with options and saves, a land behind New Game |
| [text](games/text/_.c) | a game told and played in text, on a screen or in a terminal |

What they look like:

| [<img src="../img/samples/platformer.gif" width="270" alt="platformer">](games/platformer/_.c) | [<img src="../img/samples/topdown.gif" width="270" alt="topdown">](games/topdown/_.c) | [<img src="../img/samples/thirdperson.gif" width="270" alt="thirdperson">](games/thirdperson/_.c) |
| :---: | :---: | :---: |
| [platformer](games/platformer/_.c) | [topdown](games/topdown/_.c) | [thirdperson](games/thirdperson/_.c) |
| [<img src="../img/samples/firstperson.gif" width="270" alt="firstperson">](games/firstperson/_.c) | [<img src="../img/samples/firstperson_smooth.gif" width="270" alt="firstperson_smooth">](games/firstperson_smooth/_.c) | [<img src="../img/samples/graybox.gif" width="270" alt="graybox">](games/graybox/_.c) |
| [firstperson](games/firstperson/_.c) | [firstperson_smooth](games/firstperson_smooth/_.c) | [graybox](games/graybox/_.c) |
| [<img src="../img/samples/cube.gif" width="270" alt="cube">](rendering/cube/_.c) | [<img src="../img/samples/button.gif" width="270" alt="button">](ui/button/_.c) | [<img src="../img/samples/voxels.gif" width="270" alt="voxels">](terrain/voxels/_.c) |
| [cube](rendering/cube/_.c) | [button](ui/button/_.c) | [voxels](terrain/voxels/_.c) |
| [<img src="../img/samples/menu.gif" width="270" alt="menu">](games/menu/_.c) | [<img src="../img/samples/fall.gif" width="270" alt="fall">](physics/fall/_.c) | [<img src="../img/samples/parents.gif" width="270" alt="parents">](core/parents/_.c) |
| [menu](games/menu/_.c) | [fall](physics/fall/_.c) | [parents](core/parents/_.c) |
| [<img src="../img/samples/humanoid.gif" width="270" alt="humanoid">](parts/humanoid/_.c) | | |
| [humanoid](parts/humanoid/_.c) | | |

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
