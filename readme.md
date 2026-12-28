# ZOX

**A game engine for voxel worlds, in C. Everything in it is an entity.**

![Language: C](https://img.shields.io/badge/Language-C-555555?style=flat-square&logo=c&logoColor=white)
[![ECS: Flecs](https://img.shields.io/badge/ECS-Flecs-168AAD?style=flat-square)](https://github.com/SanderMertens/flecs)
![Platform library: SDL](https://img.shields.io/badge/Platform-SDL-345995?style=flat-square)
[![License: GPL](https://img.shields.io/badge/License-GPL-6A994E?style=flat-square)](license)
[![Platforms: Windows, Linux, Android, XR, Web](https://img.shields.io/badge/Platforms-Windows_%7C_Linux_%7C_Android_%7C_XR_%7C_Web-345995?style=flat-square)](#platforms)

[![Build](https://img.shields.io/github/actions/workflow/status/deus0/zox/build.yml?branch=master&style=flat-square&label=build&logo=github)](https://github.com/deus0/zox/actions/workflows/build.yml)
[![Tests](https://img.shields.io/endpoint?url=https%3A%2F%2Fdeus.codeberg.page%2Ftests%2Fbadge.json&style=flat-square)](https://deus.codeberg.page/tests/)
[![Tests over 3s](https://img.shields.io/endpoint?url=https%3A%2F%2Fdeus.codeberg.page%2Ftests%2Fslow.json&style=flat-square)](https://deus.codeberg.page/tests/)

[**Try it**](#try-it) · [Samples](#samples) · [Make a game](#make-a-game) · [What's in it](#whats-in-it) · [Platforms](#platforms) · [Documentation](#documentation)

![A town of voxels from its wall, made with zox](img/wall.jpg)

## Try it

```bash
git clone https://github.com/deus0/zox
cd zox
bash bsh/sample.sh firstperson
```

- Linux needs git, make, gcc, cmake and what `bash bsh/deps.sh` lists (apt's names); on Windows use git bash
- The first run gets what the engine builds with, [Flecs](https://github.com/SanderMertens/flecs) and SDL
- It's on [Codeberg](https://codeberg.org/deus/zox) too

## Samples

Small programs to learn the engine from, each a single file. Run one with `bash bsh/sample.sh topdown`, see [all of them](sam/readme.md).

| [<img src="img/samples/platformer.gif" width="270" alt="platformer">](sam/games/platformer/_.c) | [<img src="img/samples/topdown.gif" width="270" alt="topdown">](sam/games/topdown/_.c) | [<img src="img/samples/thirdperson.gif" width="270" alt="thirdperson">](sam/games/thirdperson/_.c) |
| :---: | :---: | :---: |
| [platformer](sam/games/platformer/_.c) | [topdown](sam/games/topdown/_.c) | [thirdperson](sam/games/thirdperson/_.c) |
| [<img src="img/samples/firstperson.gif" width="270" alt="firstperson">](sam/games/firstperson/_.c) | [<img src="img/samples/firstperson_smooth.gif" width="270" alt="firstperson_smooth">](sam/games/firstperson_smooth/_.c) | [<img src="img/samples/graybox.gif" width="270" alt="graybox">](sam/levels/graybox/_.c) |
| [firstperson](sam/games/firstperson/_.c) | [firstperson_smooth](sam/games/firstperson_smooth/_.c) | [graybox](sam/levels/graybox/_.c) |
| [<img src="img/samples/cube.gif" width="270" alt="cube">](sam/rendering/cube/_.c) | [<img src="img/samples/button.gif" width="270" alt="button">](sam/ui/button/_.c) | [<img src="img/samples/voxels.gif" width="270" alt="voxels">](sam/terrain/voxels/_.c) |
| [cube](sam/rendering/cube/_.c) | [button](sam/ui/button/_.c) | [voxels](sam/terrain/voxels/_.c) |
| [<img src="img/samples/menu.gif" width="270" alt="menu">](sam/games/menu/_.c) | [<img src="img/samples/humanoid.gif" width="270" alt="humanoid">](sam/parts/humanoid/_.c) | |
| [menu](sam/games/menu/_.c) | [humanoid](sam/parts/humanoid/_.c) | |

## Make a game

A game is a project of its own, with the engine as its submodule: [how to make one](doc/howto/game.md), from nothing to its builds online.
Those made with it so far, each open source:

| Game | What it is |
| :--- | :--- |
| [zoxel](https://github.com/deus0/zoxel) | a procedural voxel rpg, the biggest |
| [zeland](https://github.com/deus0/zeland) | a cozy island of smooth hills |
| [zixel](https://github.com/deus0/zixel) | a 2D land, seen from the side |
| [zwarm](https://github.com/deus0/zwarm) | a 2D land, seen from above |
| [zedit](https://github.com/deus0/zedit) | the engine's editor, as an app |

## What's in it

| | |
| :--- | :--- |
| 🧱 **Terrain** | voxels in octrees that stream as you walk, smooth low poly land, 2D tilemaps |
| 🌍 **World generation** | biomes, caves, towns, roads and dungeons, from a seed |
| 🕺 **Bodies** | bones, joints, clothes and held items, moved by forces |
| 🧩 **Node graphs** | models, textures, sounds and dialogue made by graphs, edited in the engine's own editor |
| 🎨 **Rendering** | Vulkan and OpenGL, lights, day and night, particles, post effects |
| 🖱️ **UI** | windows, menus, lists, inventories, on a screen or in a headset |
| 🎮 **Play** | keyboard, gamepad, touch and XR input, split screen, saves, networking |

## Platforms

One codebase, built for each of these on every push. Vulkan is the flagship, OpenGL the fallback for older graphics cards.

| Platform | Arch | Graphics |
| :--- | :--- | :--- |
| 🪟 **Windows** | x64 | Vulkan, OpenGL |
| 🐧 **Linux, SteamOS** | x64, arm64 | Vulkan, OpenGL |
| 🤖 **Android** | arm64 | Vulkan, OpenGL ES |
| 🥽 **Android XR** (OpenXR headsets) | arm64 | Vulkan, OpenGL ES |
| 🌐 **Web** | wasm | WebGL 2 |

Every push runs the [tests](https://deus.codeberg.page/tests/) before anything is built: Linux on OpenGL (in software) and the web
build in Chromium. Windows and Android are built, not yet tested on each push.

## Documentation

- [Onboarding](doc/howto/onboarding.md): build it, how its modules and systems are laid out, tests, picking up a task
- [What a game's code holds](doc/howto/game_code.md)
- [All the docs](doc/_.md)

## License

Free and open source under the GPL ([license](license)).
