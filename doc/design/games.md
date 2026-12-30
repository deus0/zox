# Games

The games made with the engine, each a project of its own: [zoxel](https://github.com/deus0/zoxel), zedit, zixel, zwarm and zeland. Each is a place to try and refine one
kind of game: what it needs goes in the engine, the game itself is data and rules. How to make one: [game.md](../howto/game.md).

| Game | View | What it is | What it refines | State |
|---|---|---|---|---|
| zoxel | 3D, first and third person, VR | the voxel rpg ([what it is](https://github.com/deus0/zoxel/blob/master/doc/overview.md)) | everything | playable |
| zixel | 2D, from the side | a platformer: run and jump, digging later | tilemaps, 2D physics, gravity and jumping | hills to walk, run and jump over; solid tiles |
| zwarm | 2D, from above | swarms closing in, one hero among them | tilemaps, topdown walking, many 2D characters at once | open land to walk, water and rock in the way |
| zeland | 3D, third person | a cozy adventure: explore an island and collect ([its design](https://github.com/deus0/zeland/blob/master/doc/design.md)) | terrain without voxels, its physics | a walk about an island, rocks to pick up |
| zedit | windows | the editor | the editor's windows, docks and node graphs | opens on its windows |

An idea for one later (2026-12-30, no name yet): you're the [director](director.md). A map of a world, its years going by, events to spend on it and people who live with them. It grows out of the tool
that watches a world's years ([time.md](time.md#watching-it)), so it comes after that, and what it refines is the world's simulation.

## 2D: zixel and zwarm
The two share everything that isn't the point of view: tile blocks, chunks of tiles, the tilemap, the 2D character,
its camera. A thing only one needs is still an engine module when it's general (gravity, a swarm's steering); what a
tile is and where the land goes is the game's.

| | zixel | zwarm |
|---|---|---|
| Up on the screen | up | north |
| Gravity | yes | none |
| The world | columns of ground, air over them | ground everywhere, no air |
| In the way | every tile that's solid | water and rock |
| Camera | close, on the character | further out, to see what's coming |

A tile looks by what's beside it: grass hangs over the edge of its soil, a wall has a dark rim, corners are round, and now and then
one has pebbles or a shell. See [blocks.md](blocks.md#looks-by-place).

A character is a small person of parts (hair, hat, shirt, arms, legs, scarf), each by its seed. It breathes and blinks when it stands,
its legs and arms swing as fast as it walks, and it holds a stride in the air.
