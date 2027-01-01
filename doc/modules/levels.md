# Levels

Rooms, doors, lifts, plates and crates made by node graphs, for a game with no terrain. `src/levels`.

## Who owns what

- `src/levels`: what a level's lines mean, its building, its plates and what they power, the way about it
- `src/nodes`: the graphs, their lines and files ([nodes](nodes.md))
- `src/physics`, `src/colliders`: solid boxes, what's loose, capsules on them ([physics](physics.md))
- `src/portals`: the portals on them ([portals](portals.md)). A level only says where none open (`PortalProof`)
- the game: its rooms (`res/graphs`), its characters and who plays them

## Using it

- `spawn_level(world, parent, name, alone)` builds `res/graphs/<name>.graph` once it's read; `LevelBuilt` is on it then
- a name can have values for its file after it: `"chambers seed=5"`. By a level's seed its `roll`s come out ([seeds](builder.md#seeds)), those of every file in it
  too, and each thing it builds is given a seed of its own: two of one name in one file are alike, another file's are others. No seed: all as designed
- a room is a file, a level a file that puts rooms together. Change one and the rest stay as they are
- places are metres: a thing's is the middle of its bottom, a room's the middle of its floor. North is +z, east +x

```
level chambers
graph file=gap
graph file=weight at=0,0,20
```

A file's first line `place at=0,0,0` is what `at=` on its `graph` line moves: all of it.

## Lines

| Line | Makes |
| :--- | :--- |
| `place at=` | where the rest of the file is from |
| `room at= size= thick= portals=` | a floor, walls and a ceiling; `size` is inside them. `portals` is `none`, `walls`, `all` or a side |
| `box at= size= tilt= turn= portals=` | a wall, a ledge, a ramp (`tilt`, degrees); `portals=yes` opens to them and is lighter |
| `build from= at= turn= portals=` | walls or a house by a graph of their own ([builder](builder.md)), its values in quotes with its name: `from="stool legs=4"`, before a `doorway` or after: that doesn't cut them |
| `doorway at= size=` | a hole in every room and box above it in the graph |
| `door at= size= signal= rise= seconds= slide= look=` | goes up while powered. With `slide=` it's two halves, each that many metres to its side, into the wall. `look=` is a [build](builder.md) that's drawn for it, `solid=no`, told how `wide=` and `high=` its doorway is, made around the middle of the doorway: of two halves the one to the west, the other is the same turned over |
| `lift at= size= signal= rise= seconds= look= frame=` | up and down while powered, 3 seconds at each end |
| `switch at= size= signal= by= stays= look= frame=` | a plate, by `any` one, a `crate`, or `all` of the characters. `stays=yes`: once on, always |
| `crate at= size= mass= alone= look=` | loose. `alone=yes`: only for one on their own |
| `portal at= size= turn= pair= signal=` | one that's there from the start, out to the north by its `turn`. The two of a level with the same `pair` lead to each other. With a `signal` they're shut until it has been on |
| `spawn at=` | where one starts, and comes back to after a fall |
| `way at=` | a place characters without a player can walk by |
| `graph file=` | another file |

- A plate's light says who presses it: `press_any`, `press_crate` and `press_all`, lights of the level's realm ([colors](colors.md#lights)), or orange, red and green
  where it has no theme
- `look=` on a lift, a switch or a crate is a [build](builder.md) that goes where it goes, `frame=` one that stays: rails, a rim. Both are made from the middle of its
  bottom, and given what they have to fit: a switch's `size=` across and `light=`, its colour by who presses it, a lift's `size=`, `high=` (its rise) and `thick=`,
  a crate's `size=`, `high=` and `deep=`
- `signal` is its file's own: two rooms can both have a signal 1. All the switches of a signal have to be on
- neither a door nor a lift comes down on someone, or shuts on them
- what falls 20 metres under the level is back at its `LevelRest`

## The way about

`level_path_find(world, from, to)`: the next place to walk to, over the `way`s that see each other and through the portals open now.
`found` is 0 when there's no way yet, which is how a character knows a portal's needed.

## Tests

`level_cut` (a hole cut in a box), `level_crate` (a loose box on solid ones, and through a hole),
`level_build` (builds in a level), `level_door` (a door in two halves), `level_portal` (its own portals, and one waiting for its switch), `level_sight`
(senses see no further than a solid box).
