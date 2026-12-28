# Samples

Small programs to learn the engine from, and to try things in while working on it. Each is one file, read from top to
bottom, with what it shows at its end. In reading order:

| Sample | What it shows |
|---|---|
| [hello](hello/_.c) | an entity, a component and a system that logs |
| [systems](systems/_.c) | tags, a query, a phase, moving over time, an observer |
| [cube](cube/_.c) | the player's camera, the sun and a lit mesh that turns |
| [button](button/_.c) | a window with a label, and a button that changes it |
| [voxels](voxels/_.c) | a realm's blocks and biomes, its land streamed round a free camera |
| [platformer](platformer/_.c) | a side on 2D land of tiles, walked and jumped |
| [topdown](topdown/_.c) | a 2D land seen from above, a villager on it |
| [thirdperson](thirdperson/_.c) | a body on smooth land, a camera that turns round it |
| [humanoid](humanoid/_.c) | a person built from a table of parts and a table of joints |
| [firstperson](firstperson/_.c) | a land of blocks walked in first person |
| [firstperson_smooth](firstperson_smooth/_.c) | the smooth land walked in first person |
| [graybox](graybox/_.c) | a level of plain boxes with no terrain: walls, a ramp, a step, crates |
| [menu](menu/_.c) | a whole game: a start screen, a main menu with options and saves, a land behind New Game |
| [text](text/_.c) | a game told and played in text, on a screen or in a terminal |

What they look like:

| [<img src="../img/samples/platformer.gif" width="270" alt="platformer">](platformer/_.c) | [<img src="../img/samples/topdown.gif" width="270" alt="topdown">](topdown/_.c) | [<img src="../img/samples/thirdperson.gif" width="270" alt="thirdperson">](thirdperson/_.c) |
| :---: | :---: | :---: |
| [platformer](platformer/_.c) | [topdown](topdown/_.c) | [thirdperson](thirdperson/_.c) |
| [<img src="../img/samples/firstperson.gif" width="270" alt="firstperson">](firstperson/_.c) | [<img src="../img/samples/firstperson_smooth.gif" width="270" alt="firstperson_smooth">](firstperson_smooth/_.c) | [<img src="../img/samples/graybox.gif" width="270" alt="graybox">](graybox/_.c) |
| [firstperson](firstperson/_.c) | [firstperson_smooth](firstperson_smooth/_.c) | [graybox](graybox/_.c) |
| [<img src="../img/samples/cube.gif" width="270" alt="cube">](cube/_.c) | [<img src="../img/samples/button.gif" width="270" alt="button">](button/_.c) | [<img src="../img/samples/voxels.gif" width="270" alt="voxels">](voxels/_.c) |
| [cube](cube/_.c) | [button](button/_.c) | [voxels](voxels/_.c) |
| [<img src="../img/samples/menu.gif" width="270" alt="menu">](menu/_.c) | [<img src="../img/samples/humanoid.gif" width="270" alt="humanoid">](humanoid/_.c) | |
| [menu](menu/_.c) | [humanoid](humanoid/_.c) | |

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
