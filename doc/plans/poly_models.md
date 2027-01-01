# Poly models by node graphs
A model of triangles is a graph file, as a wall is: the robots, the crates and the portal gun first (zoles), then Zeland's characters, rocks and trees.
In `src/models/poly`, on top of [the builder](../modules/builder.md).

## What there is
- **Zeland**: a character is a table of capsules, each on a bone, some on both sides, each a tint (`capsule_look`, bones/ins/capsule_body.c). Rocks and
  trees are made from a seed (models/poly)
- **The builder**: shapes, cuts, mirrors, joins, soft normals, textures, materials and baked light from a file, and a range by a seed.
  What it makes stands still

## What's added
| Where | What |
|---|---|
| builder | a range drawn from a graph's seed: one file, many crates |
| models/poly | a model made once and shared by all who look the same |
| models/poly | the rock and the tree as lines, in graphs with the rest |

## Steps, each with its test
1. [x] `ball`, `revolve`, `tube`, `repeat` and `bevel` in the builder, and values with sums in a graph's file (2026-12-31)
1. [x] A cake, a telephone, a desk and a keyboard, `res/graphs/poly`, on the desk behind zoles' menu (2026-12-31)
2. [x] A crate from a graph in place of the plain box: the same size and weight to whoever carries it (2027-01-01)
3. [x] The portal gun, held in the hand (2026-12-31)
3. [ ] Its light the colour of the portal it shot last
4. [x] A skeleton made of a model's own lines, one a bone (`thigh file=robot_thigh at=..`): `spawn_model_body` (2027-01-01)
4. [ ] Zeland's bear (`ins/capsule_body.c`) as a graph of such lines, its table gone
5. [x] Textures on the models: paint, brushed metal, rubber, wood, cloth, lit as they're drawn so what moves has them (2027-01-01)
5. [ ] A texture's pixels shared by all sections that have it, its tint put on as it's drawn: each has a copy now
5. [x] The robot remodelled: shells, a visor, drums at its joints, pistons; two of them told apart by colour and eyes (2027-01-01)
5. [x] The chambers' things: a pressure plate, a lift, a light, a camera, a monitor, a panel, a window, a bridge emitter, a workstation (2027-01-01)
5. [x] Models of models, sums and numbers on wires, shapes for shells and machines (sizes along a sweep, rings, coils, thickness), faces on each other found (2027-01-01)
5. [ ] A model made once and shared by all who look the same: each robot's sixteen graphs are run for it alone
5. [ ] Soft normals lit as they're drawn, so what moves can have them: a lit material with a normal a corner
5. [ ] Drawn textures shared by builds as the realm's children, linked to their nodegraph (`TextureGroup` is so): now they're under their graph (`BuilderTextures`)
5. [x] Seeds: a `roll` in a file, every model of `res/graphs/poly` unlike in shape, surface and colour by its seed, its colours by what they're for from its realm's
   theme, and a tool that measures it (2027-01-01)
5. [x] A seed of its own for each robot, crate and desk in zoles, by its realm's, and a theme a game. Its doorways are of many sizes, the gates made to fit
5. [ ] `poly_graphs` takes 65 seconds, over what a test may: each model is worked out three times, its baked light with it
6. [ ] Seeds, then rocks and trees by graph, and Zeland's character
