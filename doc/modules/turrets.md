# Turrets

A turret ([design](../design/turrets.md)) is a block with moving parts, not a character: a block already is placed by its
item, lit, broken, dropped and saved with its chunk. The module adds what sees, turns and fires.
Its attack is a skill and its level a stat, the ones characters have.

```
BlockTurret (a block kind)      its base's model (ModelLink), its head's (TurretHeadLink), its attack (TurretSkillLink),
                                RadiusFloat, TurretMotor
Turret (its block vox)          Target, TargetPosition, RadiusFloat in the world, AllyLink to who placed it
├ skill (Shoot)                 an instance of its kind's
├ soul (StatSoul)               its level and xp
└ mount (TurretPart)            a hinge about the base's way out, all the way round; not drawn
  └ head (TurretPart, TurretHead)   a hinge across the mount, -20 to 90 degrees; drawn, what the turret fires from (MuzzleLink)
```

## Making a kind
Two models a block in size and a shoot skill of the realm's that costs nothing, then its block, as any with a model:

```c
const entity e = spawn_realm_block_model(world, realm, seed, name, metal, 1, depth, base, base, direction_front);
block_set_turret(world, e, head, skill, range, (float2) { speed, pull });   // blocks, radians a second, and a second
```

- The base lies with its back (-z) on its side. The head is drawn about its middle: barrel +y, top +z
- `block_set_turret` makes its shots spare the blocks they hit (`SkillSparesBlocks`). What they're drawn as is the
  skill's `ModelLink`, else a cube ([skills.md](skills.md#where-one-fires-from)). Any skill will do: one with a laser's shoots a laser
- `spawn_block_graph_turret_base` and `spawn_block_graph_turret_head` are graphs for both: the model's `Color` is the
  metal, the head's input `eye` its eye's colour. `spawn_block_graph_turret_bullet` is a shot for them, its front -z

## Its side
`BlockClinging`: its block data is the way to the side it was placed on, from the face aimed at
(`item_place_plan`), and vodes3 turns its base by it ([block_joins.c](../../src/chunks/chunks3/fun/block_joins.c)).

## What's saved
Only its block data (`turret_data`, fun/data.c), with its chunk: its side, who placed it, and once it has any xp its level and
xp. Its parts, skill and soul are made again from that as its block vox spawns.

- Who placed it is a player's index, as pals are kept by their player. `turret_side` links that player's character (`AllyLink`), again
  as they get another (a respawn): neither harms the other, and they get the xp it gets. No one there, it fights on alone
- `turret_soul_system`: its xp or level changed (`DataDirty`), so its data, its skill's damage and its health are written

## A frame
| System | Phase | What it does |
|---|---|---|
| `turret_sight_system` | update | the foe it has checked: `TargetPosition` where it is, `Target` 0 once it can't shoot it. One frame in ten, each on its own frame, `TurretSearching` on it |
| `turret_search_system` | update | those with `TurretSearching`: `Target` the closest foe in its range, over its surface, no block between (`sense_line_clear`, [senses.md](senses.md)) |
| `turret_look_system` | update | the head's light, fade and detail are its base's |
| `turret_glance_system` | post update | `TargetPosition` with no target: a slow sway |
| `turret_aim_system` | contacts | a torque on each hinge (`Alpha3D`) by its `TurretMotor`, added to any other |
| `turret_turn_system` | physics | the hinges turned by their torque, stopped at their `JointLimits` |
| `turret_fire_system` | update | each of its skills used (`ActivateBegin`), once ready and a shot along its barrel would pass within 0.15 metres of its target |
| `turret_recoil_system` | update | the frame a shot leaves, the head is kicked up (`Alpha3D`) |

- All of them run on the workers. What only the main thread does, a shot spawned, a level's sound and sparks, is in skills and stats
- `turret_on_spawned` makes the parts (`vode_set_turret`) as the block vox spawns (`BlockSpawned`). They're its children and go with it
- `Omega3D` is never set from outside: to move a head, add to its `Alpha3D`
- The spin systems and the bones' leave the hinges alone: they are `Jointed`, and no skeleton's
- A paused realm stops them, their `ClockLink` is the terrain
- A turret's block vox only stands near a camera, so one far off does nothing

## Other attacks
`turret_fire_system` uses any `Skill` of a turret's and knows none. A beam, an area or something that slows is another skill given to
`block_set_turret`, with its own system in skills (as `shoot_system`) that asks `user_shoot_point` where from. What a hit leaves on
who it hits is the skill's `OnHitLinks`.

## Health
Its block's own (`BlockHealth`), on its block vox (`StatValue`) where a hit takes from it (`block_damage_queue_system`), a tenth more
a level, as its damage. A hurt one is whole again as its chunk comes back.

## What they cost
`perf_turrets`, 72 foes moving about them, milliseconds a frame of their own systems (release, 2026-12-28; those on workers add up
every worker's, so it takes less time than that):

| Turrets | Average | Slowest frame | Each looking for the closest every frame, before |
|---|---|---|---|
| 10 | 0.13 | 0.27 | 0.19, slowest 0.33 |
| 100 | 1.06 | 1.60 | 1.88, slowest 2.75 |
| 500 | 4.10 | 5.79 | 6.59, slowest 9.45 |

Half of it is the lines of sight to the foes they have. The main thread's part is 1.5 at 500.

## Tests
By hand for now: `bash bsh/tst.sh <name>`

| Name | What it checks |
|---|---|
| `turret_joints` | on a floor, wall and ceiling: onto points all round, never over its motor's speed or pull nor past a limit, straight round to a point behind it, back after a knock, still while paused |
| `turret_place` | placed on each of a block's 6 sides by aim: its way out the side's, its parts in place, gone once it's dug |
| `turret_sight` | the closest, not through a wall, not a pal, a dead one, one too far or one under its floor |
| `turret_shoots` | a monster dies of its shots and it has the xp. They leave from its barrel's end, kick its head and miss its own block |
| `turret_keeps` | who placed it, its level and xp, through its chunk's file and a new turret made of it. A respawned placer's side again |
| `perf_turrets` | nothing, it measures: 10, 100 and 500 of them (`--release`) |

To look at it: `bash bsh/tool.sh view_turrets` ([tools.md](../engine/tools.md#view_turrets-turrets-aiming)).
