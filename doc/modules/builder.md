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

A geometry, a mesh, a material, a texture, a transform, something placed, or a number. A name is one of these, and is wired only where that fits: a wrong one in a
file is answered with those that do. In code `node_wire` refuses it and `node_connects` asks ([kind.c](../../src/nodes/fun/kind.c)).

A kind of node is a tag, and what all of it share is on that tag: its pins, each with what it carries (`NodeLine`), and its step (`BuilderKind`). Both are said
once, a line a kind, at the end of [io/lines.c](../../src/builder/io/lines.c). To add one: a tag in `com`, its step in `fun`, its pins and that line.

Names are for who reads them. What a pin's `from=` names is linked to it (`ValueLink`) as its graph gets ready, a value of another file's to the variable it is
there (`GivenLink`): a run goes by links.

## Lines

Shapes, each with `at=`, and `size=` where it has one:

| Line | Makes |
| :--- | :--- |
| `box bevel=`, `prism`, `ramp` | a box, its edges cut off `bevel` metres; a roof, its ridge north to south; a slope up to the north |
| `sweep points=x,y,.. path=x,y,z,.. steps= end= twist= loop=` | an outline taken along a path: a moulding, a rail, a gutter. `end` is how wide its end is, 0 a point, `twist` degrees by then, `loop=yes` back to its start |
| `sweep sizes=w,h,.. to=x,y,.. round= bend=` | the same, of another size at each point of its path (a helmet, a shoe, a bottle that isn't round), or another outline by its end, of as many corners. `round` takes the corners off its outline, `bend` those of its path, metres |
| `ring points=out,up,.. from= turn= sides= round=` | an outline taken round the middle, all the way or `turn` degrees of it from `from`: a collar, a tyre, a guard over a quarter |
| `coil size= turns= thick= sides=` | a wire round a column: a spring, a winding, a thread |
| `part file=` | all another file would place, as one shape with its materials: see [models of models](#models-of-models) |
| `ball sides=` | a ball, or an egg by its `size` |
| `revolve points=out,up,.. sides=` | an outline turned round its middle: a cup, a bell, a cake |
| `tube points=x,y,z,.. thick= sides= steps= end= loop=` | a round tube along points. `steps` over 1: it bends through them, a cord. `bend=0.05`: straight, its corners rounded, a pipe. `end=0.3`: a branch, a horn |
| `plane cells=` | flat, looking up, in cells |
| `cylinder sides= top=` | a column of 3 to 24 sides. `top=0`: a cone |
| `stairs steps=` | up to the north |
| `arch thick= sides=`, `pipe thick= sides=` | half a ring to walk under, a whole one standing |
| `polygon points=x,z,.. height= round=` | a floor plan of any outline, its corners rounded |
| `face points=x,y,z,.. of=` | one face, on a geometry or a new one's first |
| `mesh from=` | a mesh there is, by its name (`BuilderSource`; `cube` is one) |

On a geometry. `faces=` is which: `all`, `top`, `bottom`, `sides`, `north`, `south`, `east`, `west`, or `last`, those the line before made;
`above=` and `below=` are metres their middle is between, `looking=x,y,z` those that face that way, `every=2` every other of them, `chance=0.3 roll=` that share by a
seed:

| Line | Does |
| :--- | :--- |
| `extrude faces= distance= along=` | moves them out as one, under 0 in, or `along` a way |
| `inset faces= amount=` | a border round each, the middle its last |
| `subdivide faces= times=` | each in four |
| `slice faces= at= along=` | an edge across them, for a band of another colour |
| `cut at= size= turn= shape=` | takes a `box`, an `arch` or a `round` one out, through it along z: a doorway, a window, a niche. Its sides are the last |
| `repeat count= at= turn= scale=` | that many of it, each placed from the one before: a row, a ring (`turn=0,45,0` and 8), a winding stair. 0: none |
| `transform`, `mirror axis= at=`, `flip`, `delete`, `roughen amount= seed=` | |
| `thicken amount=` | an open skin given a thickness, inwards under 0: a dome cut from a ball, a shell, a hood |
| `follow path= count= steps= bend= loop= upright=` | copies of it along a path, each looking on along it: posts, tiles, lights |
| `scatter onto= faces= count= seed= scale=low,high apart= up=` | copies strewn on another's faces, by their area: grass, leaves, rivets |
| `carve with=a,b`, `overlap with=`, `unite with=` | what others take out of it, what's in both, or both with nothing hidden in them. Any closed shapes, a cut's sides of the other's material |
| `bevel amount=` | every edge of a closed shape cut off, where `box bevel=` is a box's |
| `smooth times=` | rounded all over: each time four faces for one |
| `twist turn= axis=`, `bend turn= axis= toward=`, `taper to= axis=`, `bulge amount= axis=` | bent out of shape from its low end to its high. It bends where it has points: `slice` or `subdivide` it first |
| `jitter move= turn= size= seed=` | each piece of it a little its own way. A piece is all that shares points: a slab, a leaf |
| `paint faces= color= to= axis=` | darkened by a colour, from one to another along an axis; `vary amount= seed= each=` each piece or face its own shade |
| `align to=`, `align onto= faces=` | its up to a way, or on the middle of another's face |
| `combine of=a,b`, `join of=a,b` | one of many. `join` also takes out the walls between those that touch |
| `recalculate normals angle=`, `set normals to= away=` | round over edges under an angle; all one way, or away from a point |
| `bake light size= reach= amount= ground=` | dark corners and the sun's shadows, worked out every `size` metres; `reach` is how far off something darkens. After the rest, before its mesh |
| `uv mapping as= size=`, `set uv uvs=`, `texture transform scale= turn= offset=` | how a texture lies: `box`, once over each `face`, or `round` a column, `size` metres a tile |

What it's drawn with, and what's put in the world:

| Line | Makes |
| :--- | :--- |
| `texture from= size= seed=` | a texture's graph drawn |
| `material color= texture= brightness= alpha= glow= metal= rough= from=` | `alpha` under 1 is see through, `metal` and `rough` how it [shines](#what-shines), `from` a material there is |
| `material properties of=` | another of one, changed |
| `apply material material= faces=`, `apply texture texture= as= size=` | on faces of a geometry, or on a mesh or its `section=` |
| `generate mesh of=` | a mesh to draw, a section a material |
| `place at= turn= scale= by=` | a transform, in another's by `by=` |
| `spawn mesh of= at= turn= scale= by= space= solid=` | it in the world. `space=world`: wherever the build is |
| `instance mesh of=` | another of something placed |
| `array of= count=x,y,z spacing=x,y,z` | up to 1024 of a mesh |
| `set transform of=`, `parent of= to= keep=` | moves something placed; puts it in another, where it was unless `keep=no` |
| `origin at= turn=` | what's after it is from there |
| `graph file= at= turn= scale= by=` | another file's, all it places put there |

## Values

A file names values and works out its lines by them, so one file is many models:

```
build stool
value legs=3 height=0.45 wide=0.32 wood=170,120,70
material wood_look color=$wood
cylinder leg at=$wide*0.35,0,0 size=0.03,$height,0.03
repeat of=leg count=$legs turn=0,360/$legs,0
```

- `$name` alone is the value as it's written, a colour or a word too. In a sum it's a number: `+ - * /` and brackets, no spaces. Over 0 is 0
- a value is used by the lines after it, and by values after it
- a number node's name is a function in one, by the same maths: `sin($way)`, `random($seed,2,4)`, `pick(less($i,3),1,2)`, `floor`, `round`, `root`, `least`, `most`, `mix`, `%`
- `if=` on any line leaves it out at 0. `each i=1,6` to `next` reads its lines for every one, `$i` in them; one in another, 256 turns at most:

```
each i=1,$steps
box stone at=0,0,$i*0.4 size=1,0.1*$i,0.38
combine path of=stone if=less($i,2)
combine path of=path,stone if=less(1,$i)
next
```

- others are given by whoever builds it: `spawn_build(world, parent, "stool legs=4 height=0.7", ..)`, or a line of another file,
  `graph file=stool legs=4`. Any input of a line can be given too, `leg.size=..`. One that nothing takes is an error
- a build's name with its values is 63 letters at most. For more, a file of its own with a `graph file=` line
- a `$` is worked out as the file is read: a graph written back has the numbers

## Seeds

One file is as many models as it has seeds: `spawn_build(world, parent, "crate seed=5", ..)`, or `graph file=crate seed=5`. What a seed changes is a `roll`, a value
with what else it can be:

```
build stool
roll legs=3,3,6,1 height=0.45,0.35,0.7 seat=round|round|square
value wood=natural:170,120,70
```

- `name=is,low,high`: a number from low to high. With a fourth, in steps of that from low: 1 is whole numbers
- `name=this|that|that`: one of them, and one written twice comes twice as often. Sums can be in either: `high=$wide,$wide*0.5,$wide*2`
- with no seed, or 0, it's the first: the model as it was designed. Who builds it can give it as any value, and it's that whatever the seed
- each is drawn by its name and its file's, not by its place: a roll added, moved or taken out changes no other's. In an `each`, each turn has its own
- a file in it has its seed too, unless its line gives another. So the two arms of a robot, of one file, are alike. For two that
  aren't: `value seed=0` in the file, and `seed=$seed*2` on one of its lines
- the `seed=` and `roll=` of a line (`jitter`, `scatter`, `roughen`, `vary`, `faces= chance=`) are mixed with it, each line's another. Only a `texture`'s isn't: every other one is drawn
  and kept, so a file rolls a few, `roll scuffs=1|2|3|4` and `texture skin from=painted seed=$scuffs`

What a good roll changes, most seen first: how long parts are to each other, how many there are, which of a few there is, what sticks out. All of it larger is the same model again.
What has to fit stays a value: a door's outline, a prop's size where a level says it.

## Colours of a realm

A material's colour can say what it's for, before what it was designed as:

```
value shell=primary:206,210,214 band=secondary:214,140,70 light=glow:255,170,70
material shell_look color=$shell
```

Built in something with a colour theme (a realm), it's the theme's for that, by the build's seed, and its textures are tinted by it. With no theme it's the colour written. Given by who
builds it as a plain colour it's that. The roles there are, and a game's own: [colors](colors.md#what-a-colour-is-for).

## What a realm's things are made of

A texture can say what it's for too, before the one it was designed with:

```
texture shell_skin from=shell:painted seed=$scuffs
texture grip_skin from=dark:rubber
```

Built in something with a colour theme it's one of the textures for that ([a skin](../patterns/textures.md#a-skin)), by the theme's seed: all shells of a realm are enamel, those
of another bare plate, and a thing's own seed is only its wear. With no theme, or where no texture is for that, it's the one written. `from=painted` alone is always that.

- keep what has to be known in every realm out of it: a wall that takes portals has one look
- a texture takes its colour from its material, so what's for `shell` has to be light and grey

## What shines

```
material steel_look texture=steel_skin color=226,230,234 metal=1 rough=0.35
material cup_look texture=enamel_skin color=196,90,110 rough=0.25
```

`rough` is 1 for what's dull, as all is with nothing said, and near 0 a mirror. `metal` is 1 for bare metal: what it reflects is of its colour and it has little light of its own. Paint,
enamel, glaze and icing are no metal and only have a `rough`. A metal with no `rough` has 0.4.

- it reflects a made up room, not the one it's in: dark under, light over, a band of light as lamps are, and the sun. It moves as you walk past, which is what says metal
- it needs a texture: dark spots of it are duller, so scratches and grime show in the light. A material without one that's to shine is refused
- soft normals are kept, and lit as it's drawn: what shines can be carried and turned. Glass (`alpha`) doesn't shine
- 0.25 to 0.5 reads as metal at the size things are here. Under 0.1 the made up room shows

## How unlike its seeds are

`bash bsh/tool.sh model_variety crate robot --themes 1,2,3` makes sixteen of each, each read, run and meshed by itself, and measures them. Its report is numbers, nobody has to look:

| Number | |
| :--- | :--- |
| made | of 16: built, with no point that's no number |
| unlike | how many aren't another again: an outline 0.01 or a surface 0.02 apart from all before it |
| shape | of each two, the part of their outlines that isn't shared (1 - IoU), the mean of front, side, corner and top, each drawn as large. 0.1 is strong, under 0.04 weak |
| structure | the same with each as wide, high and deep too. What's left is no stretch: another part, another number of them |
| size | how much larger one is, by its diagonal. Large here and 0 in shape: only scaled |
| surface | where both are, how much lies nearer, further or turned another way |
| seeds apart | of each two, how far their colours are, OKLab, by how much of each is seen. 0.02 can just be told |
| off its theme | how far its colours are from any of its theme's. Near 0.05 is of that realm |
| themes, seeds | the same seed in two themes, and two seeds in one: the first is the larger where a realm is a place of its own |
| faces | on each other in any of them: a roll can bring two faces together that weren't |

The first seed is made twice, and has to be the same to the last point. `--against` an earlier run's folder says before and now. A graph that's weak by these has rolls that
don't show, or none.

## Numbers on wires

A number can be worked out as the graph runs, by nodes that an editor shows as any other: `number`, `add`, `subtract`, `multiply`, `divide`, `rest`, `least`, `most`,
`less`, `pick`, `mix`, `floor`, `round`, `root`, `sin`, `cos`, `random`, and `vector x= y= z=`, three of them as a place or a size. Any input of a number or of three
takes a name, of one of these or of a value, in place of its number:

```
value tall=3
subtract up a=tall b=0.4
vector top y=up
transform of=lantern at=top
```

## Models of models

`part` makes a shape of another file, to repeat, bend, carve or strew; `graph` places it as it is, by its own `at=`, `turn=` and `scale=`: a value called one of
those there is given by a `part`, or by its input (`leg.turn=`). The words after `file=` are its values, each a pin of the node: its own
number, or a wire. A wired value has to be read by its name alone there, `turn=turn` and not `$turn`: that's said if it isn't.

```
subtract lamps a=whole b=0.5
part lamp file=street_lamp tall=lamps
repeat of=lamp count=4 turn=0,90,0
```

A `file=` is looked for beside the file it's in, then among all graphs there are: a game's file can have the engine's. Another module can have lines of its own that place
a file as `graph` does (`set_builder_group(world, kind)`): what each places is one piece with that kind's tag, all its file's under it. A body's bones are
([bones](bones.md#a-body-of-a-model)). `builder_drawn_bounds(world, e, &low, &high)` is the room a build or a piece takes.

Samples in [res/graphs/poly](../../res/graphs/poly): `column` (carved, sliced, twisted), `street_lamp` (swept, stretched by wires), `tree` (branches by an `each`, strewn
leaves), `fountain` (a carved bowl on a `column`) and `courtyard`, of all of these. `pressure_plate` (rings, springs, a cable), `camera` (shells), `wall_panel`
(a texture laid on one of its parts), `observation_window` (glass in a swept frame), `workstation` (seven other files, each at its place) and `robot` (ten, a bone each).

## Faces on each other

Two faces of other materials in one place flicker. `builder_overlaps_said(world, graph)` says where those of a graph are, the largest first, and how many;
`builder_overlaps_there(world, name, least)` those of all builds and solid boxes in the world, each where it is. What's inside of something, or stands on the
ground, isn't seen and isn't one. The `poly_graphs` test asks it of every model, and `view_poly` says it as it draws one. The cure is a centimetre: sink one, or bring it out.

## A file saved is built again

In a debug build a graph's file is looked at as the game runs. Saved, or a file in it, it's read again and every build of it made again where it is, those with
values of their own too: [sys/watch.c](../../src/builder/sys/watch.c). A wrong file is said once and what was there stays. Keep a model open in the
[turntable](../../sam/nodes/turntable/_.c) and write. A level's own lines aren't read again yet, only the builds in it.

## Good to know

- a material and a shape can't have one name in a file: a name is one kind of thing

- a cut needs closed shapes: cut before `delete` and one shape at a time where many overlap
- faces beside one that's subdivided or sliced alone keep their long edge
- solid boxes go with a shape: an extrude, a cut and a transform change them, moving some of its points doesn't. An arch and a column are many small ones
- a flat face, plain or textured, is lit as it's drawn and can turn. Soft normals (`recalculate normals angle=35`), glass, and what `bake light` works out have the sun of when they're made: they don't change with a day.
  A baked shadow is only of its own geometry, and an instance or a turned `spawn mesh` has the first one's
- `bake light` is CPU time on the frame it's built: a smaller `size` is sharper and slower
- a texture is tinted by its material's `color`: a light grey one serves any. `res/graphs/textures` has skins for what most things are of
- a texture is drawn once for each `seed=` and `size=` and shared by all builds that ask for that (`BuilderTextures`, on its graph)
- a textured section isn't drawn till it has its pixels
- every textured section has pixels of its own, so an array of many is dear: make one mesh of them with `combine` where you can
- a run is worked out first and spawned at its end, all of it in a frame

## Tests

`bash bsh/tst.sh all --module builder`: shapes, round ones, extrudes, edits and cuts by their volume, area and open edges, how it looks, its light, what's refused, builds from
files and from code, every node once, and the sample. Seeds, rolls and roles are `builder_seeds`. Swept, bent, carved, rounded and strewn shapes are in
[form.c](../../src/builder/tst/form.c). `bash bsh/tst.sh poly_graphs --module models`: every model of `res/graphs/poly`.
