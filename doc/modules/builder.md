# Builder

Walls, rooms, roofs and stairs built by node graphs: shapes put together, cut, coloured, textured and placed, with what's solid of them. `src/builder`.
It has no editor: files and code make the graphs, and an editor would make the same ones.

## Who owns what

- `src/builder`: geometry, what's done to it, the mesh made of it, and what its nodes' pins carry
- `src/nodes`: the graphs, their lines and files ([nodes](nodes.md))
- `src/textures`: a texture's own graph ([textures](../patterns/textures.md)). `src/geometry`, `src/rendering`: the meshes drawn
- `src/colliders`: the solid boxes. `src/levels`: a build in a level, `build from=` ([levels](levels.md))

## Using it

- `spawn_build(world, parent, name, position, rotation)` builds `res/graphs/<name>.graph` once it and its textures' graphs are read; `BuilderDone` is on it then
- places are metres, a shape's is the middle of its bottom. North is +z, east +x, turns are degrees
- three builds to start from: [sam/levels/builds](../../sam/levels/builds/_.c)

```
build doorway
texture concrete from=concrete
material raw texture=concrete
box wall size=4,3,0.4
cut of=wall size=1.2,2.2,1
apply material of=wall material=raw
generate mesh whole of=wall
spawn mesh of=whole at=0,0,5
```

The word after a line's kind names what it makes. `of=` is what it works on: with no name of its own it changes that, with one it makes another.

## What pins carry

A geometry, a mesh, a material, a texture, a transform or something placed. A name is one of these, and is wired only where that fits: a wrong one in a file is
answered with those that do. In code `builder_wire` and `builder_wire_out` refuse it, `builder_connects` asks. One table says it all, a row a node:
`builder_kinds` ([kinds.c](../../src/builder/fun/kinds.c)).

## Lines

Shapes, each with `at=`, and `size=` where it has one:

| Line | Makes |
| :--- | :--- |
| `box`, `prism`, `ramp` | a box; a roof, its ridge north to south; a slope up to the north |
| `plane cells=` | flat, looking up, in cells |
| `cylinder sides= top=` | a column of 3 to 24 sides. `top=0`: a cone |
| `stairs steps=` | up to the north |
| `arch thick= sides=`, `pipe thick= sides=` | half a ring to walk under, a whole one standing |
| `polygon points=x,z,.. height=` | a floor plan of any outline |
| `face points=x,y,z,.. of=` | one face, on a geometry or a new one's first |
| `mesh from=` | a mesh there is, by its name (`BuilderSource`; `cube` is one) |

On a geometry. `faces=` is which: `all`, `top`, `bottom`, `sides`, `north`, `south`, `east`, `west`, or `last`, those the line before made;
`above=` and `below=` are metres their middle is between:

| Line | Does |
| :--- | :--- |
| `extrude faces= distance= along=` | moves them out as one, under 0 in, or `along` a way |
| `inset faces= amount=` | a border round each, the middle its last |
| `subdivide faces= times=` | each in four |
| `slice faces= at= along=` | an edge across them, for a band of another colour |
| `cut at= size= turn= shape=` | takes a `box`, an `arch` or a `round` one out, through it along z: a doorway, a window, a niche. Its sides are the last |
| `transform`, `mirror axis= at=`, `flip`, `delete`, `roughen amount= seed=` | |
| `align to=`, `align onto= faces=` | its up to a way, or on the middle of another's face |
| `combine of=a,b`, `join of=a,b` | one of many. `join` also takes out the walls between those that touch |
| `recalculate normals angle=`, `set normals to= away=` | round over edges under an angle; all one way, or away from a point |
| `bake light size= reach= amount= ground=` | dark corners and the sun's shadows, worked out every `size` metres; `reach` is how far off something darkens. After the rest, before its mesh |
| `uv mapping as= size=`, `set uv uvs=`, `texture transform scale= turn= offset=` | how a texture lies: `box`, once over each `face`, or `round` a column, `size` metres a tile |

What it's drawn with, and what's put in the world:

| Line | Makes |
| :--- | :--- |
| `texture from= size= seed=` | a texture's graph drawn |
| `material color= texture= brightness= alpha= glow= from=` | `alpha` under 1 is see through, `from` a material there is |
| `material properties of=` | another of one, changed |
| `apply material material= faces=`, `apply texture texture= as= size=` | on faces of a geometry, or on a mesh or its `section=` |
| `generate mesh of=` | a mesh to draw, a section a material |
| `place at= turn= scale= by=` | a transform, in another's by `by=` |
| `spawn mesh of= at= turn= scale= by= space= solid=` | it in the world. `space=world`: wherever the build is |
| `instance mesh of=` | another of something placed |
| `array of= count=x,y,z spacing=x,y,z` | up to 1024 of a mesh |
| `set transform of=`, `parent of= to= keep=` | moves something placed; puts it in another, where it was unless `keep=no` |
| `origin at= turn=` | what's after it is from there |
| `graph file= at=` | another file's, moved by its first line `origin at=0,0,0` |

## Good to know

- a cut needs closed shapes: cut before `delete` and one shape at a time where many overlap
- faces beside one that's subdivided or sliced alone keep their long edge
- solid boxes go with a shape: an extrude, a cut and a transform change them, moving some of its points doesn't. An arch and a column are many small ones
- a textured section's light, and what `bake light` works out, are put in as it's made, from the sun then: they don't change with a day. A baked shadow is
  only of its own geometry, and an instance or a turned `spawn mesh` has the first one's
- `bake light` is CPU time on the frame it's built: a smaller `size` is sharper and slower
- every textured section has pixels of its own, so an array of many is dear: make one mesh of them with `combine` where you can
- a run is worked out first and spawned at its end, all of it in a frame

## Tests

`bash bsh/tst.sh all --module builder`: shapes, extrudes, edits and cuts by their volume, area and open edges, how it looks, its light, what's refused, builds from
files and from code, every node once, and the sample.
