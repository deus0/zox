# Genes for a body

A proposal of 2026-12-30 for step 1 of [the design](../design/genetics.md): a villager's body from its genes, and a tool that shows a crowd of them.
Steps 1 to 3 are agreed (2026-12-30) with the picks at the end. Step 5 is core, its way agreed the same day (Saves, below).

## Today

- **Every body is already its own.** Its voxels, bones, joints, colliders and mesh are made for that one character. What's shared is the models of its parts,
  6 builds of them
- So a size, a length or a shade can be anyone's own without another model. Only a shape (a nose, hair, exact muscle) needs a model of its own
- An npc's looks come from its seed, one of 10,000. Among 40 of one kind that's about 1 chance in 13 that two are the same
- There's no hair. A head is a skull, a jaw, a neck and two painted eyes, the same for all
- `Genome` (`src/genetics`) is an array of bytes on an entity of its own. Only neurals uses it. An array can't be saved or shared yet

## 1. The genes

A byte each: 0 is the least, 255 the most. These are what people are born with. The first twelve are set by looking at the crowd (2026-12-30), hair's are guesses.

| Gene | Least to most | Changes | Read by |
|---|---|---|---|
| height | 1.5 to 1.8 m | the whole body, clothes too | `HeightFloat`, there now |
| muscle | 0 to 1 | the nearest of the 6 builds | `BodyBuild`, there now |
| fat | 0 to 1 | the same | `BodyBuild` |
| hunch | 0 to 0.25 | the bend of its back | `BodyBuild` |
| arms | 0.9 to 1.1 | arm length | `ArmReach` |
| skin shade | 0.7 to 1.15 | how dark its skin is | `SkinShade`, there now |
| eye colour | the theme's, turned up to 130 degrees round the hues, short of skin's | its eyes | the head's graph, as all of a `Face` |
| eye size | 1 to 3 voxels | its eyes | the head's graph |
| eye gap | 1 to 3 voxels from its middle | its eyes | the head's graph |
| eye height | 2 voxels up or down | its eyes | the head's graph |
| nose length | flat to 2 voxels | a new box on its face | the head's graph |
| nose width | 1 or 3 voxels | the same | the head's graph |
| ears | none to 2 voxels | a new box each side | the head's graph |
| hair style | none, short, long, tail | a new part on its head | the hair's graph |
| hair length | 1 to 6 voxels | the same | the hair's graph |
| hair colour | the theme's hair colours | the same | the hair's graph |

- 16 bytes. Later ones go on the end: legs, body length, shoulders, head size, voice
- **The game declares them** in one const table: a name, a least, a most, and what it sets, a component of the body or a variable of a part's graph
- **The engine's genetics module** makes a genome from a seed, reads one gene as a value and sets what the table names. It knows nothing of people
- **A kind narrows a gene** by a least and a most of its own. That takes over from `BodyBuildRange`
- `Genome` is on an entity of its own under the character (2026-12-30, on the character itself till that's built). Systems go on reading `HeightFloat` and the rest, never the genome
- Two parents and mutation come with families. A wolf is another table

## 2. How it reaches the body

- **Sizes** are set as it's born, before its parts are first put together. Bones, joints and colliders are measured from the placed parts, and a step
  from the legs, so they follow
- **Shapes** are variables of the part's graph, one graph for all, as the builds' chests are made now

Tried at 20% longer and shorter on a villager, guard, merchant and elder, dressed:

| | What was seen |
|---|---|
| legs longer | bare ankles over the shoes. 20% shorter, trousers cover the shoes |
| body longer | skin over the collar and through the waistcoat. Shorter, the helm and hood sit low |
| arms, both ways | sleeves held up, some more or less wrist |
| legs +8%, arms +7%, body -7% | looks right |

A villager stands 63 voxels tall and its grid holds 64. The last row of the table made it 64, and its grid went from 64 to 128 a side, 8 times the
cells to mesh. What that costs here wasn't measured. So lengths must not add up to a taller body: height is the one gene for that.

- **Can go in now:** height, muscle, fat and hunch by the 6 builds, arms, skin shade, eyes, nose, ears, hair
- **Wait for [clothes that fit](clothes_fit.md):** legs, body length, shoulders, head size, exact muscle and fat. Hats and helms are cut for one head
- Hair is hidden under a hat, helm or hood. Guards have flat noses, as a longer one stands out of a helm, and merchants plain faces, as
  a monocle is cut for one eye

## 3. When one has a body of its own

The design's rule is a body of its own at `SimulationLod` 0. In the code:

- land is at 0 out to 3 chunks from a player. Npcs are only spawned on such land, 2 chunks out unless the setting is raised, and go a chunk past that
- so at the setting it has now, **every npc there is stands at 0**. None is further off to wear a shared body
- a room's host has npcs round every player, at 0 as well, though it can't see them. It needs their bones and colliders, not their faces
- another player's machine has copies with the same seed, so the same genes and the same body
- blocks have a distance of their own (Unique Blocks, 2 chunks), and so do ragdolls

**Decided 2026-12-30: its own at `SimulationLod` 0, the one its kind shares past it.** Today that's its own from birth, as all npcs are at 0. The change
over is wanted for more people and for drawing further off, so what makes a body's models takes a lod: 0 its own, further off the shared build
nearest to its genes. Height, arms and shade are its own at every lod, they cost no model.

- **What sets it:** the `SimulationLod` of the tunk it stands in, no second distance. It's by the nearest player of all, so it's one answer for a
  room, and what moves bones is the same wherever it's simulated
- **What drawing needs beside it:** its own coarser meshes by `RenderDepth`, as now, and one thing more, whether this machine's camera is near. A host's
  people round another player are at 0, and it draws none of them

That second one isn't needed yet. A host makes heads it doesn't see, a tenth of a millisecond each. If exact bodies prove heavier, "seen from this
machine" is added then, for shapes only: what moves bones has to be the same wherever it's simulated.

## 4. What it costs

A release build on the PC, a new game standing in its town, 80 seconds, the middle of 59 bodies made. The profiler was on, and most were made while
loading.

| Step | Time | Where |
|---|---|---|
| its slots | 0.05 ms | main thread |
| listing its parts | 0.04 ms | a worker |
| its voxels | 5.3 ms, 11.6 at most | a worker |
| its bones | 0.09 ms | main thread |

That's paid for every npc today, with 290 KB of voxels and bones each. What genes add is the models that aren't shared:

| Its own | Main thread | Memory |
|---|---|---|
| head | 0.1 ms | 20 KB |
| hair | not built, a head's at a guess | |
| every part of the body | 1.1 ms | 125 KB |
| a shirt to fit, as shirts are made now | 3 to 6 ms | 90 to 130 KB |

| Npc range | Npcs | Villagers | Of them within 2 chunks | Heads for all villagers | Whole bodies for all |
|---|---|---|---|---|---|
| 2, as it's set | 39 | 26 | 24 | 2.6 ms, 0.5 MB | 28 ms, 3.3 MB |
| 4, the most | 73 | 41 | 26 | 4 ms, 0.8 MB | 44 ms, 5.1 MB |

- Memory is the voxels only, not what the gpu holds. Building the mesh wasn't timed apart
- **Heads and hair:** no limit of their own. Models already stop at 4 ms a frame, and that's all of a town's heads
- **Whole bodies, later:** a body a frame, a town in about half a second
- **Shirts are the dear part.** A shirt for each body would cost more than the body, so exact builds wait for a fit made on a worker

## 5. The change over, unseen

It's to be built (step 4). Until then none happens: a body's shown once its parts are ready. The way is there, the one a hat put on takes: the old mesh stays until the
new one is ready, and bones keep their pose. If bones never change in it, only the skin's shape does. Reasoned from the code, not run mid step. Step 4 films it.

## 6. Saves

- One that lives in a town isn't saved. It comes back from its place's seed
- A pal and a player keep their genome, 15 bytes. That needs saves and sharing to take an array of bytes, a small change in `src/_/trees`: one more kind of
  value there, saved and journalled as the rest are
- Genes chosen, or had from two parents, can't come from a seed, so families and character creation need it too
- More genes on the end leave the old ones as they were

## 7. Steps

Each lands alone.

1. **Genes and the crowd** (done 2026-12-30). The table, a genome from a seed of any size (not 10,000), and height, muscle, fat, hunch, arms and shade set from it. `view_character`
   gets `--crowd <n>`: that many of a kind side by side, dressed, each with its genes in the text. Engine tests: one seed gives one genome, a gene stays in its range
2. **Faces** (done 2026-12-30). Eyes, nose and ears as variables of the head's graph, a head each
3. **Hair.** Its part, styles and colours, hidden under what covers it
4. **People further off.** Npcs past the land at `SimulationLod` 0, at the lod of the tunk they stand in, wearing shared bodies. One walking is filmed as it changes
   each way, and it isn't seen. Measured with 100, 300 and 1000 people about: average and slowest frame, memory
5. **Kept** (done 2026-12-30). A genome is an entity under its character, the genetics module's: made from the seed, loaded, or had from parents. One that's given is saved and shared as any other
   component is (a list of bytes, [trees.md](../engine/trees.md)). A seed's own is neither, it comes back by itself
6. **After clothes that fit:** legs, body length, shoulders, head size, exact muscle and fat
   Each goes through `genes_walk` as soon as it moves a joint: walked and shoved at its least and most (height from 1.4 to 2 m and arms from 0.8 to 1.2 pass)

Clothes that fit and feet as physics come before steps 3 to 6 (2026-12-30). Families, then wolves, start after 5.

## To choose

| | Choice | Pick |
|---|---|---|
| 1 | Its own body from birth, or only when near | its own at `SimulationLod` 0, shared past it (decided 2026-12-30). All npcs are at 0 today |
| 2 | Exact muscle and fat now, or the nearest of 6 | the nearest of 6 until clothes fit, or skin shows through shirts |
| 3 | Leg and body lengths now, or after clothes fit | after. Height and arms now |
| 4 | Saves and sharing take an array of bytes (core) | yes, at step 5 |
| 5 | How different people are | gentle at first, 1.5 to 1.8 m, then set by looking at the crowd |
| 6 | Hair and eye colours from the realm's theme, or natural ones | the theme's, as skin is |
