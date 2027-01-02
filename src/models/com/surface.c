// what a surface node draws a box as (fun/surfaces.c)
typedef enum {
    surface_wood,       // planks across a wide side, a grain along them, a knot here and there
    surface_staves,     // wood, its planks upright (a barrel)
    surface_rings,      // a log's cut end: rings, a dark rim
    surface_metal,      // a lit rim, a few dents and scratches, rivets along a hoop
    surface_cloth,      // a weave, a stitched hem
    surface_straw,      // short strands
    surface_clay,       // rings from its wheel round it, a speck here and there
    surface_end
} surface_type;
