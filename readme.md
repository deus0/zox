# ZOXEL

**A procedural voxel RPG about exploration, discovery, and the strange things beyond the known world.**

[![Play on itch.io](https://img.shields.io/badge/Play_on-itch.io-FA5C5C?style=flat-square&logo=itchdotio&logoColor=white)](https://deus0.itch.io/zoxel)
![Language: C](https://img.shields.io/badge/Language-C-555555?style=flat-square&logo=c&logoColor=white)
[![ECS: Flecs](https://img.shields.io/badge/ECS-Flecs-168AAD?style=flat-square)](https://github.com/SanderMertens/flecs)
![Platform library: SDL](https://img.shields.io/badge/Platform-SDL-345995?style=flat-square)
![License: GPL](https://img.shields.io/badge/License-GPL-6A994E?style=flat-square)
[![Platforms: Windows, Linux, Android, XR, Web](https://img.shields.io/badge/Platforms-Windows_%7C_Linux_%7C_Android_%7C_XR_%7C_Web-345995?style=flat-square)](#platforms)

[![Build](https://img.shields.io/github/actions/workflow/status/deus0/zoxel/build.yml?branch=master&style=flat-square&label=build&logo=github)](https://github.com/deus0/zoxel/actions/workflows/build.yml)
[![Tests](https://img.shields.io/endpoint?url=https%3A%2F%2Fdeus.codeberg.page%2Ftests%2Fbadge.json&style=flat-square)](https://deus.codeberg.page/tests/)
[![Tests over 3s](https://img.shields.io/endpoint?url=https%3A%2F%2Fdeus.codeberg.page%2Ftests%2Fslow.json&style=flat-square)](https://deus.codeberg.page/tests/)

[**Play**](#play) · [Platforms](#platforms) · [Explore](#the-world) · [Features](#features) · [Build](#build-from-source) · [Documentation](#documentation) · [Development](#development)

![A view from a town wall overlooking the town, flowers, and surrounding wilderness](img/wall.jpg)

*The world is waiting.*

## The World

Mountains rise from ancient forests. Roads lead to walled towns. Dungeons lie beneath the earth, and strange creatures wander through the night.

You begin with very little. Beyond the horizon lies a procedurally generated world waiting to be explored, altered, and understood.

**The world is not a collection of levels. It is a place.**

### Features

| | |
| :--- | :--- |
| 🌍 **Procedural worlds** | Explore mountains, forests, lakes, caves, ruins, and vast wilderness. |
| 🧱 **Voxel terrain** | Shape the world around you. Gather resources and build something of your own. |
| 🏘️ **Towns & settlements** | Discover walled towns, homes, roads, and the characters who inhabit them. |
| ⚔️ **Combat & equipment** | Fight creatures, discover items, and equip your character. |
| ✨ **Character progression** | Develop skills, improve your stats, and shape your journey. |
| 📜 **Quests & dialogue** | Meet strange characters, take on quests, and discover what the world has hidden away. |
| 🎮 **Local co-op** | Explore together with split-screen multiplayer. |

## Play

Download the latest playable builds on itch.io.

[![Download Zoxel](https://img.shields.io/badge/Download_Zoxel-itch.io-FA5C5C?style=for-the-badge&logo=itchdotio&logoColor=white)](https://deus0.itch.io/zoxel)

Zoxel is in active development. The world is still growing.

## Platforms

One engine and one codebase, built for each of these every day. Vulkan is the flagship, OpenGL the fallback for
older graphics cards.

| Platform | Arch | Graphics | Get it |
| :--- | :--- | :--- | :--- |
| 🪟 **Windows** | x64 | Vulkan, OpenGL | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🐧 **Linux, SteamOS** | x64, arm64 | Vulkan, OpenGL | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🤖 **Android** | arm64 | Vulkan, OpenGL ES | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🥽 **Android XR** (OpenXR headsets) | arm64 | Vulkan, OpenGL ES | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🌐 **Web** | wasm | WebGL 2 | [play in your browser](https://deus.codeberg.page) |

Every push runs the [tests](https://deus.codeberg.page/tests/) before anything is built: Linux on OpenGL (in
software) and the web build in Chromium. Windows and Android are built, not yet tested on each push. Nightly builds
are also on [GitHub](https://github.com/deus0/zoxel/releases/tag/nightly).
Smaller games made with the same engine are projects of their own: [zeland](https://github.com/deus0/zeland) (smooth terrain), [zixel](https://github.com/deus0/zixel) (2D, side view), [zwarm](https://github.com/deus0/zwarm) (2D, from above) and [zedit](https://github.com/deus0/zedit) (the editor).

## Build from Source

Zoxel is free and open source software, released under the GPL and written in **C**, using the [Flecs](https://github.com/SanderMertens/flecs) Entity Component System and SDL.

```bash
git clone https://codeberg.org/deus/zoxel
cd zoxel
./bsh/build.sh --release
```

New to the project? Read the [onboarding guide](doc/howto/onboarding.md) for build instructions, module structure, systems, tests, and picking up a development task.

The [samples](sam/readme.md) are the shortest way in: small programs, from a first entity to a voxel world.

### Samples

Small programs to learn the engine from, each a single file. Run one with `bash bsh/sample.sh topdown`, see [all of them](sam/readme.md).

| [<img src="img/samples/platformer.gif" width="270" alt="platformer">](sam/games/platformer/_.c) | [<img src="img/samples/topdown.gif" width="270" alt="topdown">](sam/games/topdown/_.c) | [<img src="img/samples/thirdperson.gif" width="270" alt="thirdperson">](sam/games/thirdperson/_.c) |
| :---: | :---: | :---: |
| [platformer](sam/games/platformer/_.c) | [topdown](sam/games/topdown/_.c) | [thirdperson](sam/games/thirdperson/_.c) |
| [<img src="img/samples/firstperson.gif" width="270" alt="firstperson">](sam/games/firstperson/_.c) | [<img src="img/samples/firstperson_smooth.gif" width="270" alt="firstperson_smooth">](sam/games/firstperson_smooth/_.c) | [<img src="img/samples/graybox.gif" width="270" alt="graybox">](sam/games/graybox/_.c) |
| [firstperson](sam/games/firstperson/_.c) | [firstperson_smooth](sam/games/firstperson_smooth/_.c) | [graybox](sam/games/graybox/_.c) |
| [<img src="img/samples/cube.gif" width="270" alt="cube">](sam/rendering/cube/_.c) | [<img src="img/samples/button.gif" width="270" alt="button">](sam/ui/button/_.c) | [<img src="img/samples/voxels.gif" width="270" alt="voxels">](sam/terrain/voxels/_.c) |
| [cube](sam/rendering/cube/_.c) | [button](sam/ui/button/_.c) | [voxels](sam/terrain/voxels/_.c) |
| [<img src="img/samples/menu.gif" width="270" alt="menu">](sam/games/menu/_.c) | [<img src="img/samples/humanoid.gif" width="270" alt="humanoid">](sam/parts/humanoid/_.c) | |
| [menu](sam/games/menu/_.c) | [humanoid](sam/parts/humanoid/_.c) | |

## Documentation

Browse the [docs](doc/_.md) for the engine, game design, and what’s in progress.

## Development

Follow the development of Zoxel, explore the source, and see how the world evolves.

[Codeberg](https://codeberg.org/deus/zoxel) · [Mastodon](https://mastodon.gamedev.place/@deus) · [Twitter / X](https://x.com/deusxyz) · [itch.io](https://deus0.itch.io/zoxel)

---

*The world is larger than the horizon.*

**Go find out what is beyond it.**
