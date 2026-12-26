# Dungeons
What dungeons get next. How they work now: [modules/dungeons.md](../modules/dungeons.md), the ideas behind them:
[design/dungeons.md](../design/dungeons.md).

## Rooms
- [ ] Boss enemies: a boss in a big fancy room of its own
- [ ] Doors between rooms and corridors
- [ ] Trap rooms: the doors lock behind you, and you must fight the enemies to leave
- [ ] More levels: floors under floors, stairs between them
- [ ] Other room shapes, light, chest contents saved

## The core
- [ ] A dungeon core block, hidden behind the boss room. It knows the dungeon's layout and repairs it, placing blocks again
  where they were broken
- [ ] The dungeon levels up on deaths inside it, more from a higher level
- [ ] Dungeon zones: a core spawns in a zone, as mountains and towns do, and slowly builds its dungeon. A dungeon is
  there only in a region at SimulationLod 0 (the player's and those next to it)

## Looks
- [ ] A dungeon's own minimap while you're in it, of the level you're on
- [ ] Its blocks: a mossy look, patterns grown from a texture (wfc)
