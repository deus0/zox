# Components many modules write, to look at

Components the systems (`sys/`) of 4 modules or more write. Who owns a value isn't clear when many set it, and two in the same frame
can lose one ([thread safety](../engine/thread_safety.md)). Written by `bash bsh/lint/shape.sh --save`, do not edit.

- Some are meant to be: a place or a rotation is set by whatever moves a thing
- What an entity is given as a system spawns it counts too, so look at the code before the number

| Component | Owner | Written by | Modules |
|---|---|---|---|
| `Position3D` | transforms | 21 | actions, animations, bones, cameras, characters, controllers, editor, levels, pals, parts, physics, portals, senses, sharing, skills, sky, terrains, transforms, ui, vodes, vrays |
| `Rotation3D` | transforms | 14 | animations, bones, cameras, characters, controllers, levels, pals, parts, physics, portals, transforms, ui, vodes, vrays |
| `GenerateCounter` | _ | 11 | biomes, caves, continents, dungeons, heights, lights, mountains, musics, npcs, towns, vegetation |
| `LocalRotation3D` | transforms | 9 | actions, bones, controllers, dialogues, levels, pals, parts, turrets, vodes |
| `DestroyInTime` | timing | 8 | huds, models, particles, skills, sounds, stats, timing, vodes |
| `LocalPosition3D` | transforms | 8 | actions, animations, bones, controllers, levels, pals, terrains, transforms |
| `Position2` | transforms | 8 | animations, huds, particles, physics, senses, sky, terrains, transforms |
| `VoxelNode` | chunks | 8 | caves, chunks, dungeons, heights, models, towns, vegetation, vodes |
| `Brightness` | rendering | 7 | characters, pals, particles, skills, turrets, ui, vodes |
| `ChunkBlocks` | chunks | 7 | caves, chunks, dungeons, heights, towns, vegetation, vodes |
| `Color` | colors | 7 | editor, geometry, huds, models, particles, portals, vodes |
| `Target` | _ | 7 | ai, controllers, editor, npcs, pals, turrets, ui |
| `TextureSize` | rendering | 7 | builder, editor, maps, models, particles, textures, ui |
| `Acceleration3D` | physics | 6 | bones, characters, controllers, levels, physics, sharing |
| `Layer` | transforms | 6 | editor, huds, maps, quests, stats, ui |
| `Omega3D` | physics | 6 | bones, controllers, levels, physics, terrains, turrets |
| `RenderDepth` | rendering | 6 | bones, chunks, parts, terrains, turrets, vodes |
| `TextureData` | textures | 6 | builder, editor, maps, meshing, textures, ui |
| `Velocity3D` | physics | 6 | levels, npcs, pals, physics, portals, terrains |
| `Alpha3D` | physics | 5 | bones, characters, dialogues, physics, turrets |
| `AnimationStart` | animations | 5 | animations, huds, models, particles, stats |
| `LayoutPosition` | transforms | 5 | editor, huds, maps, transforms, ui |
| `LayoutSize` | transforms | 5 | editor, huds, particles, transforms, ui |
| `NodeDepth` | chunks | 5 | chunks, heights, models, parts, terrains |
| `Scale1` | transforms | 5 | animations, pals, skills, transforms, vodes |
| `TextData` | ui | 5 | dialogues, editor, plots, stats, ui |
| `Acceleration2D` | physics | 4 | characters, controllers, npcs, physics |
| `ActivateBegin` | timing | 4 | actions, pals, skills, turrets |
| `Alpha` | rendering | 4 | animations, huds, maps, particles |
| `BarLevel` | ui | 4 | actions, huds, stats, ui |
| `BlockDatas` | chunks | 4 | chunks, dungeons, towns, vegetation |
| `Bounds3D` | transforms | 4 | actions, bones, models, vodes |
| `FaceDirection` | characters | 4 | ai, characters, controllers, portals |
| `MeshIndicies` | rendering | 4 | bones, meshing, rendering, ui |
| `MeshRenderCount` | rendering | 4 | bones, lights, meshing, rendering |
| `MeshVertices` | rendering | 4 | bones, meshing, rendering, ui |
| `MouseLock` | inputs | 4 | apps, characters, controllers, dialogues |
| `OutlineColor` | rendering | 4 | editor, huds, particles, ui |
| `Rotation2` | transforms | 4 | huds, maps, physics, transforms |
| `Scale3` | transforms | 4 | levels, models, skills, transforms |
| `Seed` | _ | 4 | models, networking, neurals, vodes |
| `StatValue` | stats | 4 | items, stats, turrets, vodes |
| `VoxelNodeQueue` | chunks | 4 | chunks, dungeons, terrains, vodes |
