# Graphs

Node graphs are how the game is made: what is generated (textures, vox models, bodies) and what is said and done
(dialogues, quests) are graphs, built and tuned in the editor, by design work as much as by code.

## Making

- one graph per thing made (a frame texture, a block model, a glyph): a blueprint, its variables (colours, sizes,
  shapes, a seed) giving each its variety; no copies of a graph per style
- graphs combine: a node can take other models in (a multi wfc node: a head model and a chicken make chicken heads)
- every generated texture and vox model comes from a graph
- choices are nodes: a dialogue offers its replies (accept or decline a quest) and follows the one chosen
- making things is quick: a window's textures or a new model appear at once, not over seconds
- a graph is made in code or in a file, both the same graph once made (decided 2026-12-29). Code where it makes many: variants, parts repeated by a
  rule, a shape worked out from others. A file where it's one thing of its own, better tuned by hand and looked at again and again. Both stay,
  each with samples to learn it from
- a picture that moves is one graph with flows (idle, walk): a flow says how many frames it has, how fast they go, and what moves in it. The parts
  are the same in each, no frame is drawn by hand
- it makes a group: a child for each flow, its frames that flow's children, a plain texture each, drawn and uploaded once. Those that look the same share
  one, and keep only which flow they're in and where. Showing a frame is picking its texture. Models that move are to get the same shape
- a body in a picture is points that go through key poses, and curves through them: limbs, a torso, sleeves. A joint gives its place at any moment
  of the flow, so what hangs from it (hair, a scarf, a coat's tail) is where it was a little before, later towards its end
- hair is a node that places locks round a head by its seed, each a curve

## Structures

To come, before land (2026-12-30): a house is a vox too, a voxel a block, so a graph makes it as it makes a chair. A new kind of building is a file ([structures.md](structures.md)).

- its nodes say what a builder would: a room, walls round it, a floor over it, a roof of a kind (gable, hip, a spire), a door, a row of windows, stairs, a chimney, a room beside a room
- it's drawn in roles and not blocks: wall, frame, roof, floor, glass. The town it's in says what each is made of there, so one church is of wood in the woods and of sandstone in the dry
- what it takes in: how wide and deep and how many levels, which way its door looks, a seed, and **its town's own values** ([towns.md](towns.md#each-its-own)). So one file gives a street of cottages
  with no two alike, and those of another town are plainly another town's
- **places are marked in it:** a bed, a chest, a counter, a forge, where someone stands to work, where a lamp hangs. What lives there finds them by those
- one structure can be in another: a tower on a church, a stall on a shop, dungeon rooms later
- checked as blocks are, in words: a door that's shut in, a level with no way up, a room with no light, a bed nobody reaches. And seen from outside, from above, and a level at a time

## Land

To come (2026-12-30): a chunk is a vox as any model is, so a graph makes it as well. A new kind of world is a file, tuned while looking at it, and not code.

- the nodes are the maths: noise, a distance, a curve, a mix, a mask, a fill of a block up to a height. One graph goes from numbers to the chunk's voxels
- what it takes in is what's known of the place: where the chunk is, its tunk's maps (height, biome, climate), the realm's seed and blocks ([tunks.md](../modules/tunks.md))
- a tunk's maps are flat pictures, and can be made by graphs the same way, once for all the chunks over each other
- a biome is its values and, if it's stranger than others, a graph of its own: floating islands, valleys under a dead sun ([caves.md](caves.md)), pillars
- a realm's seed picks numbers in it and never code. The same graph gives the same land on every machine
- **what's built isn't in it**: homes, towns, dungeons and bridges are things of their own, placed into the land ([structures.md](structures.md)). They ask how high and how steep it
  is, and the ground levelled for them is drawn over the tunk's maps before the graph reads those, as towns and roads do now
- each node works on the whole chunk at a time and not voxel by voxel, to be as fast as what's written by hand
- seen as a chunk alone, as any vox is, and as wide land from above, as a value is turned
- a chunk of a world can be looked into: its graph opened with what went in at that place, and what each node made of it, so what's odd in the land is found at the node it comes from
- **a realm keeps the graphs it was made by**, in its own folder. Today it keeps its seed and the chunks that were changed, and the rest is made again by whatever the code is by
  then, so a better mountain moves the land of every old world and leaves a step round what was built. With its graphs an old world stays as it was, and new ones get the new land
- who joins a room is given the host's graphs with the seed, so both make the same land whatever version or changes each has
- a node's maths is kept once worlds are made by it: a better noise is a new node beside it

## The editor

- graphs are designed in the editor: placed, linked, their variables tuned, the result previewed as it changes
- the editor manages creation work: which graphs exist, what uses them, what each makes

What a node is: [nodes.md](nodes.md). How graphs run: [engine/graphs.md](../engine/graphs.md).
