# Simulation

The world lives by itself, as in Dwarf Fortress: what happens in it comes from its land, its people and what they did before, not from a script or
a list of looks. It's the deepest part of the game and grows a system at a time over a long while. How it's built is in
[its plan](../plans/world_simulation.md).
How big a step it takes, and how years go by, is [time.md](time.md).

## What it means

- a world starts with land, resources and settlers. Its towns, roads and ruins come from years lived before a player arrives ([history.md](history.md))
- it goes on as you play, and what a player does is part of it: nothing puts back what they built or broke
- a cause makes the next thing: rain a river, a river a town, a town a road, a road trade. A new system adds causes to those there already
- everything alive has needs, a home, a family and genes of its own ([genetics.md](genetics.md)), and acts on what it knows, not on what the game knows

## How closely

- how closely a thing is simulated goes by how near it is (`SimulationLod`): in full by a player, a step coarser further off, a region as numbers
  at the end
- it's one measure for all of it: land, blocks, bodies, brains and plants (to come, 2026-12-30: today land has it, plants and bodies go by a distance of
  their own)
- it decides which level of a thing is generated: land's detail, a body of one's own or a shared one, a tree's leaves. So more can live and be drawn further
  off (decided 2026-12-30)
- what a thing becomes when it's far is what it was, told shorter: a town's people a count, with those met kept by name. Come near, it's told in full
  again and nothing contradicts what was seen
- the realm has one time. What wasn't watched for a while is brought up to it as it's met

## Who controls whom

- a player's character and an npc are the same thing: a body, stats, skills, gear and genes. What differs is what drives it, a player's input or a mind
  of its own (decided 2026-12-30, to come)
- so anything one can do the other can, and a player may take over a character, or leave theirs to a mind

## Levels and genes

- as an npc gains a level it picks which stats go up, by its genes: one grows strong, another quick (decided 2026-12-30, to come)
- genes may also give more for the same level, so some are simply stronger (proposed 2026-12-30)

## In its favour

- it runs without a screen or a player, so years of it are checked in seconds
- the same seed lives the same history till a player is in it
- when a rule gives dull or broken worlds, the rule is changed, not its results by hand
