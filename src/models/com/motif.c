// a motif node's patterns
typedef enum {
    motif_cobbles,      // rounded stones fitted together
    motif_columns,      // tall posts, broken here and there
    motif_slabs,        // staggered courses
    motif_flakes,       // thin flat plates
    motif_crystals,     // big facets, a light and a dark side each
    motif_ripples,      // wavy layers
    motif_swirls,       // contours, as marble's
    motif_zigzags,      // chevrons
    motif_scales,       // rows of round scales, each over the row under it
    motif_spots,        // round spots with a rim, on a plain ground
    motif_web,          // threads round big cells
    motif_weave,        // strips over and under
    motif_mosaic,       // square tiles, big and small
    // set in a stone's plates
    motif_gems,         // cut diamonds
    motif_cubes,        // square crystals
    motif_seams,        // a slanted seam of shards
    motif_drifts,       // soft mounds, glinting here and there
    motif_fractures,    // straight cracks right through, as glass
    motif_end
} motif_type;
// a motif node's look: which pattern, and how it's drawn
typedef struct {
    byte motif;     // motif_type
    byte size;      // percent of its usual
    byte gap;       // hundredths of a u: the dark between its features
    byte dark;      // percent: the gaps' colour of the block's, sand's soft, stone's deep
    byte contrast;  // percent: how far its shades spread from the block's colour
    byte second;    // percent of its features in the vox's SecondaryColor (they glow: its node's "glow")
    byte third;     // in its TertiaryColor
    byte grain;     // percent of its voxels a shade off, its features' edges as ragged if not hard: soil's crumbs
    byte hard;      // its features' edges lit from above, stone's
} BlockMotif;
zoxc(NodeMotif, BlockMotif);
