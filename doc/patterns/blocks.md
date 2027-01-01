# Add a block

A block is a small graph: colours, boxes of them, and what each colour is made of. One of a kind (a stool, a jar) is a file, with no code.
One made by a rule (a crate's planks, variants of each other) is [made in code](#in-code). Both run the same nodes.

## As a file

A file in the game's `res/graphs/blocks/`, `<name>.graph`. The game needs no build for it and every realm gets the block.

```
# a stool: a round seat on four legs, a bar between them on each side
block stool fill=wood decor=1
tint wood
tint dark brightness=0.6
block box voxel=wood position=2,9,2 size=12,3,12 bulge=0        # the seat, round
block box voxel=dark position=4,0,4 size=2,9,2                  # the legs
block box voxel=dark position=10,0,4 size=2,9,2
block box voxel=dark position=4,0,10 size=2,9,2
block box voxel=dark position=10,0,10 size=2,9,2
block box voxel=wood position=6,4,4 size=4,1,2                  # the bars
block box voxel=wood position=6,4,10 size=4,1,2
block box voxel=wood position=4,4,6 size=2,1,4
block box voxel=wood position=10,4,6 size=2,1,4
surface voxel=wood of=wood
surface voxel=dark of=wood
```

1. **The first line**: `block <name>`, then
   - `fill=` its main colour, needed. A colour is a pick of the realm's theme by name (`wood`, `clay`, `steel`), so it's another in each
     realm. The names are in the game's [colors.c](https://github.com/deus0/zoxel/blob/master/src/colors/sys/colors.c), and a wrong one is answered with all of them
   - `sound=` how it sounds hit, `wood` unless said
   - `smash=clay health=3,5` it breaks apart with that sound. Its health is from the first number to the second, a hit takes 1 to 3
   - `light=240` it gives off light, 255 the most
   - `tag=BlockClayPot` only for code that looks for its kind ([the tags](../../src/blocks/com/_.c))
   - `decor=1` it's for a home: a table, chair, lamp, pot plant, bookshelf, rug, clock, painting, stool or vase. Shops sell those. Not for what's
     outside, stores or works: a barrel, a beehive, a lantern post, a counter
2. **Its colours**, before the boxes, each with a label the boxes call it by:
   - `tint <label>` the fill, `brightness=0.6` a darker one of it
   - `swatch <label> color=<pick>` another colour, `glow=255` it shines
3. **Its boxes**: a cube of 16 a side. `position` is the box's low corner, x,y,z, y up, its front +z. `size` is how far it goes from there, so
   position and size together are 16 at most.
   - A later box draws over the earlier ones. `voxel=0` cuts a hole
   - `bulge=0` makes it round, standing up: a barrel's middle is wider with `bulge=2` or 3
   - `lean=3` with it tilts it: over its height it goes 3 further in z, all inside its `size`, its ends square to it. What's on the end of one that
     leans has the same lean for its height (3 over 9 high is 1 over 3), or it stands up straight on it. Round things are rounder the finer Block Res is
   - Each box is one piece of its surface, so a plank or a post is a box of its own
   - Every part touches another by a side, and one stands on the floor (y 0)
4. **What they're made of**, last: `surface voxel=<label> of=` `wood` (planks and grain), `staves` (upright planks), `rings` (a log's cut end),
   `metal` (a lit rim, scratches, rivets), `cloth`, `straw` or `clay`. It's also what makes each seed's block another. A colour that glows
   or is see through has none.

A graph holds 64 lines after the first. The whole format, and what a wrong line says: [io/nodes.md](../io/nodes.md#short-form).

Check it, no build needed:

```sh
bash bsh/tool.sh view_block my_jar.graph        # out/view_block/my_jar.png, and its faults in words
bash bsh/tool.sh view_block_graph my_jar.graph  # each line's node, with the block as it leaves it
```

A block is done when it says `no faults` and the picture is what you meant ([what's looked for](../engine/tools.md#view_block-and-view_item-one-block-or-item-and-its-faults)).
To start from a block made in code, `view_block "lantern post" --write my_post.graph` writes it as a file.

## In code

Follow the [lantern post](https://github.com/deus0/zoxel/blob/master/src/blocks/ins/lantern_post.c): its palette, its graph and its realm's block
in one file under `zoxel/src/blocks/ins/`.

- **The palette**: a number a colour, in the order the graph adds them, a `#define` each.
- **The graph**: start `last` at the graph and pass its address to each [helper](../../src/models/ins/block_graphs.c): `block_graph_tint`,
  `block_graph_swatch`, `block_graph_box`, `block_graph_round`, `block_graph_leaning`, `block_graph_surface`. The rules are a file's: sixteenths of a block, later over
  earlier. Repeated shapes go in a loop or a function of their own. Reuse a graph when only the colours change:
  [snow](https://github.com/deus0/zoxel/blob/master/src/blocks/ins/snow.c) uses sand's. More in [nodes](../howto/nodes.md) and [graphs](nodes.md).
- **The realm's block**: a [role seed](../engine/seeds.md), a pick for its fill, and a `block_pick` for each swatch, by the swatch's name.
  [spawn_home_block](https://github.com/deus0/zoxel/blob/master/src/blocks/fun/home.c) makes furniture, with `NULL, 0` for no swatches. A custom model calls
  `set_block_picks` itself, as [bed.c](https://github.com/deus0/zoxel/blob/master/src/blocks/ins/bed.c).
- **Its place**: include the file and create the graph in [ins/_.c](https://github.com/deus0/zoxel/blob/master/src/blocks/ins/_.c), append the spawn in
  [realm.c](https://github.com/deus0/zoxel/blob/master/src/blocks/sys/realm.c), a natural block in
  [families.c](https://github.com/deus0/zoxel/blob/master/src/blocks/sys/families.c) with the climate it suits ([biomes.md](../features/biomes.md)).

A new material gets a pick in [colors.c](https://github.com/deus0/zoxel/blob/master/src/colors/sys/colors.c): its harmony, lightness and chroma. Files can name it
then too. Terrain blocks take a hue of the theme by their seed (`realm_seeded_color`). What a block does is set on its definition, such as
[friction for ice](https://github.com/deus0/zoxel/blob/master/src/blocks/ins/ice.c).

## A solid ground

It has no boxes: [spawn_model_motif](../../src/models/ins/block_motif.c) gives it a graph of its own, a
`motif` node, its child, deleted with it. The node's `NodeMotif` holds the pattern ([motifs.c](../../src/models/fun/motifs.c)),
its size, its gaps and how much its second and third colours take. Those colours come from its first, by the theme's links
([colors.md](../modules/colors.md)). A game gives each kind a `BlockMotifs`, the motifs it comes in and how it feels, as in
[motifs.c](https://github.com/deus0/zoxel/blob/master/src/blocks/fun/motifs.c): a family's blocks take a motif each (`block_motif_turn`), a named ground its
own, as [basalt.c](https://github.com/deus0/zoxel/blob/master/src/blocks/ins/basalt.c). `bash bsh/tool.sh view_realm_blocks` shows a change across realms.
