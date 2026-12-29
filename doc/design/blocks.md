# Blocks

## Solid Blocks
* They have all 6 sides
- Dirt
- Wood
- Stone

## Patterns
* A block's shape says what it is, the same in every realm; its colours say which one ([colors.md](colors.md))
* Soil crumbles: clods, pebbles, roots, scales. Speckled, ragged edges, soft gaps
* Stone is hard: slabs, columns, crystals, tiles, plates, a weave. Straight, deep dark gaps, lit edges
* Sand flows: ripples, zigzags, swirls. No gaps, a fine grain
* Ore is something set in plain rock: gems, cubes or seams. An ore's rarity is its colour, how much there is and its glow
* Snow lies in soft drifts with a few glints. Ice is clear with cracks through it
* No two kinds share a pattern, and it shows on every side, at half detail too
* A realm's soils each take another of soil's until all are used, its stones and sands too. The seed picks which, its
  size and its colours
* Named grounds keep theirs in every realm (basalt columns, slate flakes, limestone slabs), in the realm's colours

## Furniture
* Its material reads at a glance
- Wood: planks with dark seams, a grain along them, a knot here and there. A barrel's stand upright, a cut log shows rings
- Metal: a lit rim, a few scratches and dents, rivets along a hoop
- Cloth: a weave, a stitched hem
- Straw: short strands, light and dark
* All shades of the piece's own colour, so a realm's palette holds
* The grain follows the longer way of each piece, and is gentle enough that the shape still comes first
* What you read or see through stays plain: a sign's board, glass

## Smashing
* Crates, barrels and clay pots break open. Hollow inside, their shells thin
* A hit knocks small bits off where it lands, in the block's own colours. The gaps they leave are the cracks: you see in
  through them, never black lines (ordinary blocks keep those)
* Each hit opens the gaps wider and further. Left alone the block heals: the bits come back, the last gone first
* Broken, it falls apart along its gaps: the pieces drop, tumble, lie a while and shrink away
* Wood cracks and clatters, clay bursts and tinkles, each a little different every time
* It drops a coin, at times two or three, never itself
* A home has none to three of them by its side walls, clear of the door, the way in and the bed
* A pot breaks in fewer hits than a crate, a barrel takes the most

## Transparent Blocks
* Liquid blocks that render over the solids
* See-through: what's under them shows (water's sand bed, a fish in it)
- Water
- Blood
- Acid

## Lit Blocks
* Any block can change with the sky's light on it, over time: a block property (its need, what it turns into,
  how long); grassy soil out of the sky turns back to soil (doc/plans/lit_blocks.md)

## Vox Blocks
* Made up of vox models, spawned in world
* Not solid ground: see Placing
- Flowers
- Mushrooms

## Variety
* No two that grow look the same up close, and nothing far away costs for it
* Every vox block comes in a few shapes of its own, made from the realm's seed: which one a place has is its place's
- Debris: small chunks of ground rock, piled another way each
* What's organic varies most: how it grows, not only its colour
- Vines: thin stems that branch, a leaf here and there. They trail over walls, floor and ceiling alike, round corners too, and
  hang down from the ceiling, each stretch its own length
- Flowers
* What grows over more than one block joins: the realm's seed says where it crosses a block's edges, so vines run on from
  one block to the next
* Up close a flower, a vine, a tree or a pile of debris is one of a kind, grown from its own DNA: a seed from its place in the world, so it's
  the same each time you come back and nothing is saved. Further off it shows one of the shared shapes
* Tall grass keeps to its shared shapes for now (2026-12-26)
* A video setting says how far out that goes, in chunks: a slider, 0 for none on low end machines

## Looks by place
- A tile has a look for what's beside it: open above, at a side, a corner out or in, or plain. One graph draws them all, told its open sides
- Now and then a plain one is odd (pebbles, ore, a shell), by its place, so it's the same each time
- What's asked of a neighbour: nothing solid there, solid, its own kind, another kind, a tagged one
- Where two kinds meet, bits of one lie over the other, so the line between them is ragged
- Only tiles so far. A 3D block is to have the same rules, asked by each of its eight corners

## Dungeon growth
* Old halls are overgrown in patches, bare stone between: moss over some of the wall's stones, vines over all of it
* Small chunks of the wall's stone lie on the floor
* Now and then someone fell: a skull, a few bones round it, most where a light finds them. They are a body's own head and limbs,
  rotted to the bone
* Light comes in pools, a torch or a lamp now and then, dark between them

## Animated Vox Blocks
- Jump Pads
- Doors (swings open)
- Torches (fire coming out)
- Chests (opens up)

## Placing
* A held block is placed against the solid block you aim at, in the cell before its face, within reach
* Only solid ground: vox blocks (a bed, grass, flowers) aren't placed on and are never replaced; aimed at, nothing
  is placed. Exceptions where it makes sense (pipes onto pipes) later
* The cell must be air: grass in it blocks the place
* Big blocks (a bed, a door) are turned to face the way you look, their whole box must be air, and solid ground
  must be under each of their bottom cells
* The press starts the place swing; the block goes in at the swing's hit, where the preview was at the press (its
  cell kept, the rules checked again at the hit)
* The preview shows exactly where it would go, its size and turn, only where it would go in (the same rules as
  the place, never its own)
## Hitting
* A hit knocks a few bits off an ordinary block where it lands, in its own colours and as lit as it is; breaking throws many more
* A player's gamepad gives a tap as they hit one and a thump as it breaks

## Appearing and leaving
* No pop: what streams fades in and out over a short time, dithered, never a hole: terrain chunks (streamed in, a
  finer or coarser lod shown over the old one fading out), vox blocks (spawned) and npcs (streamed in, and out before
  they're removed); nothing else fades
* Placed blocks fade in too, solid ones with their faces round them there all along (later: particles with a block's animations)
* Vox blocks fade out as they stream out; loaded again while fading, they fade back in from where they were. Their
  chunk deleted outright (a teleport) deletes them at once
