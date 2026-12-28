# Turrets

- a turret is an item: attack a block's side with it in hand and it's placed there, on a floor, a wall or a ceiling,
  standing out from that side
- it can be broken and picked up like any block, and it stays in the world saved
- its base holds still. Its head turns round on it and tips up and down, by motors on joints: it speeds up, slows as it
  comes onto its aim, and can't go past its joints' limits. A knock moves it off, its motors bring it back
- it watches for monsters in its range, not for pals. It takes the closest it can see and point at: no block between,
  and not behind the side it's on. It keeps to that one till another is clearly closer
- with nothing to aim at it looks slowly from side to side
- each metal is a kind of its own: the metal's colour, and how far it sees and how fast it turns
- to come: it shoots, has health and a level, and gains xp from what it kills
  ([ideas.md](../todo/ideas.md#turrets))

How it's made: [modules/turrets.md](../modules/turrets.md).
