# Turrets

A turret ([design](../design/turrets.md)) is a block with moving parts, not a character: a block already is placed by its
item, lit, broken, dropped and saved with its chunk. The module adds only what sees and turns.

```
BlockTurret (a block kind)      its base's model (ModelLink), its head's (TurretHeadLink), RadiusFloat, TurretMotor
Turret (its block vox)          Target, TargetPosition, RadiusFloat in the world
└ mount (TurretPart)            a hinge about the base's way out, all the way round; not drawn
  └ head (TurretPart, TurretHead)   a hinge across the mount, -20 to 90 degrees; drawn, an instance of its model
```

## Making a kind
Two models a block in size, then its block, as any with a model:

```c
const entity e = spawn_realm_block_model(world, realm, seed, name, metal, 1, depth, base, base, direction_front);
block_set_turret(world, e, head, range, (float2) { speed, pull });   // blocks, radians a second, and a second
```

- The base lies with its back (-z) on its side. The head is drawn about its middle: barrel +y, top +z
- `spawn_block_graph_turret_base` and `spawn_block_graph_turret_head` are graphs for both: the model's `Color` is the
  metal, the head's input `eye` its eye's colour

## Its side
`BlockClinging`: its block data is the way to the side it was placed on, from the face aimed at
(`item_place_plan`), and vodes3 turns its base by it ([block_joins.c](../../src/chunks/chunks3/fun/block_joins.c)).
Its data is all that's saved: its parts are made again as its block vox spawns.

## A frame
| System | Phase | What it does |
|---|---|---|
| `turret_sight_system` | update | `Target`, `TargetPosition`: the closest foe in its range, over its surface, no block between |
| `turret_look_system` | update | the head's light, fade and detail are its base's |
| `turret_glance_system` | post update | `TargetPosition` with no target: a slow sway |
| `turret_aim_system` | contacts | a torque on each hinge (`Alpha3D`) by its `TurretMotor`, added to any other |
| `turret_turn_system` | physics | the hinges turned by their torque, stopped at their `JointLimits` |

- `turret_on_spawned` makes the parts (`vode_set_turret`) as the block vox spawns (`BlockSpawned`). They're its children and go with it
- `Omega3D` is never set from outside: to move a head, add to its `Alpha3D`
- The spin systems and the bones' leave the hinges alone: they are `Jointed`, and no skeleton's
- A paused realm stops them, their `ClockLink` is the terrain
- A turret's block vox only stands near a camera, so one far off does nothing

## Other attacks
A turret's attack is to be a skill, its child, used as a character's is. A beam, an area or something that slows is another
skill, not another turret.

## Tests
By hand for now: `bash bsh/tst.sh <name>`

| Name | What it checks |
|---|---|
| `turret_joints` | on a floor, wall and ceiling: onto points all round, never over its motor's speed or pull nor past a limit, straight round to a point behind it, back after a knock, still while paused |
| `turret_place` | placed on each of a block's 6 sides by aim: its way out the side's, its parts in place, gone once it's dug |
| `turret_sight` | the closest, not through a wall, not a pal, a dead one, one too far or one under its floor |

To look at it: `bash bsh/tool.sh view_turrets` ([tools.md](../engine/tools.md#view_turrets-turrets-aiming)).
