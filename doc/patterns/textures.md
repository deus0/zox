# Add a texture

A texture is a graph: what's drawn, a line at a time, each over the last. One of a kind (a tile, a character) is a file with no code, as a
[block](blocks.md) is. One used with many sizes and styles (a window's frame) is [made in code](../../src/textures/ins/graph.c). Both run the same nodes.

A file in the game's `res/graphs/textures/`, `<name>.graph`. The game needs no build for it, and finds it by its name (`find_texture_graph`).

```
# soil with grass hanging over it from an open top
texture grass size=16 tile=1
fill color=soil
specks color=soil light=-0.16 count=3 width=3
edge color=soil light=-0.32 sides=left,right,bottom width=1 ragged=0.75
edge color=grass sides=top width=4 ragged=3 amount=0.3
corners round=3.5
```

- **The first line**: `texture <name>`, its `size=` in pixels, and `tile=1` if it lies beside itself. All its numbers are pixels of that size, y up
  from the lower left, and it can be drawn larger
- **A colour** is a pick of the realm's theme (`soil`), so it's another in each realm, or `red,green,blue`. A wrong name is answered with all
  of them. `light=` makes it lighter, or darker under 0
- **A name** is made once and used after, by the word before its inputs:
  `pick skin from=pale,tan` one of them by the seed (`unlike=hair`: none that looks like that one; `like=warm lean=0.5`: the nearest to it, and half way on to it), `roll hatted chance=35` for `shown=hatted`, `swatch line color=28,24,46`
- `bash bsh/tool.sh nodegraph --schema` lists every node and its inputs

Look at it, and read what's wrong with it:

```sh
bash bsh/tool.sh view_texture grass
bash bsh/tool.sh view_texture_graph grass
```

## A graph in another

`graph skill_back color=fire` draws another file's texture in this one, by its name, so what many share is drawn once: a skill's back, a head.

- `offset=4,0 scale=0.5` where its lower left corner is and how large it is, `over=0` behind what's drawn so far, `shown=` as any part
- `color` is its swatch called `color`; its other colours are its own. Its outline goes round only it, so a back goes last: `graph skill_back over=0`
- One that's in itself is left out with an error, as is a name no file has

## A tile

- `fill`, then `specks`, `cells` (stones) or `ripples`. They go on from one tile to the next
- `edge` is along the `sides` that have nothing past them, `corners` rounds them. The block says which are open ([looks by place](../design/blocks.md#looks-by-place))
- `shown=odd`: only on the odd one now and then
- `spill ragged=2.5`, last: bits of it lie over a neighbour of another kind. Of two that both do, the lower `TilemapIndex` lies over the other
- A game spawns it with `spawn_block2_graph`

## A character

Points first, then shapes on them, the furthest away first. [zixel's](https://github.com/deus0/zixel/blob/master/src/res/graphs/textures/character2.graph) is one.

- `joint chest of=hip at=1,10` a place, on another joint. `knee elbow between=chest,hand length=11.5 bow=-1` is worked out from its two ends
- `curve leg through=hip,knee,foot width=5.4,4.2,3 color=trousers` a shape along them, as wide as said at each: limbs, a torso.
  `corner=1` bends sharply. `shade` is how much is in shadow, `ink=1` darkens what's behind it along its edge
- With `length=` a curve hangs on from its last joint: a scarf, a coat's tail. `turn` is the way it hangs (0 down, over 0 forward), `swing` how far it
  sways, `lag` how late its end is
- `hair front on=head color=hair over=1 locks=5 length=5` places locks by the seed, before the face or behind the head
- `leaves crown on=top size=66,42 count=190 width=5 color=leaf` is a clump of leaves on a joint, `width` the length of one: a few overlap, those further back darker (`light=-0.12`)
- hair's `side` is which way its head looks: 1 as drawn, -1 the other, near 0 from the front (a turn round)
- `box` for a head, a hand, an eye, `on=` a joint

## Moving

- `flow walk frames=8 stride=1.1` starts a flow: what moves in it is on the lines after. `stride` is how far one turn walks, in its own sizes. `rate=6` is frames a
  second instead, `once=1` stops on its last frame
- `joint foot at=30,3,28,3,22,3,17,3` goes through its poses in one turn, `start=0.5` half a turn later, `times=2` twice
- `wave`, `beat` make a number or a yes and no that change over the flow
- What hangs goes round with its flow too: a wave of one name in each flow, `wave stream amount=6 middle=-20 times=2`, then `turn=stream`
- A 2D character plays `idle`, `walk` and `air`: off the ground its turn is from leaping up (the start) to falling (the end).
  With a `turn` and a `land` in its file (`once=1`) it plays them as it turns round and comes down. A turn's first pose still looks the old way, the
  picture is flipped with it (`PictureFlip`)
- A graph has 112 steps at most, its output one of them: a file with more is refused
- What's drawn is written once, for every flow. `spawn_texture_group` makes them all, `play_flow` picks one ([flow.c](../../src/animations/com/flow.c))
