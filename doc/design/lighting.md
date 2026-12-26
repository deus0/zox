# Lighting

- Smooth Lighting
- Possible Realtime? - think of better methods
- Light Shafts
- Day Night Cycle
- Light Sources (Torches)
- Fireballs (light up the room)
    - when casting, itll be in hand
- Colored Lighting
    - So mana lines (like redstone) glows an eerie bluey white
- Shadows (idk how this would work)
- The look to aim for is MagicaVoxel's render: soft shade, dark corners, colours that light each other
- Anything shades what's under it by how much of a block it fills: one rule for trees, tables and people, none has its own
- Move more processing to GPU for this
- light inside is the simulation's: sky light through windows and doors, lamps and glowing blocks, never faked or
  brightened to look right; a home with small windows is dim inside by day

## Light in play (2026-12-27)

- Light isn't only for looks: whoever lives in the world sees by it and acts on it
- How well a npc sees someone goes by the light where that one stands, not where it stands itself. Keep to the shade and
  you're seen late, carry a torch and you're seen from far
- Each race has its own eyes: some see well in the dark, some are blinded by day
- Some creatures hunt in the dark, some flee from light. A lit room is safer from the first, a torch keeps the second off
- Plants grow by it
- Anything can make shade to hide in: a crown, a table, a wall you built
