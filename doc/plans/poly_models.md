# Poly models by node graphs
A model of triangles is a graph file, as a wall is: the robots, the crates and the portal gun first (zoles), then Zeland's characters, rocks and trees.
In `src/models/poly`, on top of [the builder](../modules/builder.md).

## What there is
- **Zeland**: a character is a table of capsules, each on a bone, some on both sides, each a tint (`capsule_look`, bones/ins/capsule_body.c). Rocks and
  trees are made from a seed (models/poly)
- **The builder**: shapes, cuts, mirrors, joins, soft normals, textures, materials and baked light from a file. It has no round shapes but columns, no
  bevels, no seeds, and what it makes stands still

## What's added
| Where | What |
|---|---|
| builder | `ball` and `capsule` shapes; `bevel` for soft edges |
| builder | a graph's own `value`s, and a range drawn from its seed: one file, many crates |
| models/poly | `bone name=`: what's after it is that bone's, `sided=yes` on both sides |
| models/poly | a model made once and shared by all who look the same |
| models/poly | the rock and the tree as lines, in graphs with the rest |

## Steps, each with its test
1. [ ] `ball`, `capsule` and `bevel` in the builder: closed, faces out, no more triangles than asked for
2. [ ] A crate from a graph in place of the plain box: the same size and weight to whoever carries it
3. [ ] The portal gun, held in the hand, its light the portal's colour
4. [ ] `bone`: the robot's table as `robot.graph`, the same body in play (`balance_rises`, `capsule_carry` as before)
5. [ ] The robot remodelled: panels, seams, a visor, joints, two of them told apart at a glance
6. [ ] Seeds, then rocks and trees by graph, and Zeland's character
