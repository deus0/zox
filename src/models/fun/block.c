// What the block nodes' steps share (nod/, sys/surface.c). A block's vox from its graph (doc/plans/block_vox_nodes.md):
//  its settings the vox's own components (Color, SecondaryColor, Seed, VoxUniqueColors, VoxColorRange, RubbleHeight, RubbleCount)
//  - a palette node (shades, ramp) adds colours and keeps their range on its run (ModelRun range, dark): the
//    nodes after it use the latest (voronoi, noise, field, layer, border, tufts)
//  - furniture: a palette colour a node (tint, swatch), then a box a node, in u (a 16th of a block)
//  - a random state carried along the run's seed (seed ^ 0x9e3779b9 at first), as the old builders passed one
//    along: the same voxels

// the run's random state, seeded from its vox's at first
static inline uint block_node_random(ecs* world, const ModelRun* run, entity vox) {
    return run->seed ? (uint) run->seed : (uint) zox_getv(vox, Seed) ^ 0x9e3779b9u;
}

// a palette made by one shades node: its range and dark from the vox (a pattern's: cells, rings, stems); after more than one palette
//  node, their run's range and dark
static inline byte2 block_vox_shades(ecs* world, entity vox) {
    return (byte2) { 1, (zox_has(vox, VoxUniqueColors) ? zox_getv(vox, VoxUniqueColors) : default_unique_colors) - 1 };
}

static inline byte block_vox_dark(ecs* world, entity vox) {
    return (zox_has(vox, VoxUniqueColors) ? zox_getv(vox, VoxUniqueColors) : default_unique_colors) + 1;
}

// the first palette node of a run clears it and its glows (its run has no range yet), the next ones add theirs after
static ColorRGBs* block_node_palette(ecs* world, const ModelRun* run, entity vox) {
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    if (!(run->palette & model_run_has_range)) {
        resize_ColorRGBs(colors, 0);
        if (zox_has(vox, ColorGlows)) {
            resize_ColorGlows(zox_getm(vox, ColorGlows), 0);
        }
    }
    return colors;
}

// a tint or swatch node's colour added, the latest palette range, glowing if glow (ColorGlows, the colours before it
//  none)
static void block_node_color(ecs* world, ModelRun* run, entity vox, color_rgb c, byte glow) {
    ColorRGBs* colors = block_node_palette(world, run, vox);
    add_to_ColorRGBs(colors, c);
    const byte n = colors->length;
    model_run_range(run, (byte2) { n, n });
    if (!glow || !zox_has(vox, ColorGlows)) {
        return;
    }
    ColorGlows* glows = zox_getm(vox, ColorGlows);
    const int start = glows->length;
    resize_ColorGlows(glows, n);
    for (int i = start; i < n - 1; i++) {
        glows->value[i] = 0;
    }
    glows->value[n - 1] = glow;
}

// a node's "glow": its count shades, the last added (to length), glow it, more as the vox is rarer (an ore's veins);
//  the colours before none
static void block_shades_glow(ecs* world, byte glow, entity vox, byte length, byte count) {
    if (!glow || !zox_has(vox, ColorGlows)) {
        return;
    }
    ColorGlows* glows = zox_getm(vox, ColorGlows);
    const int start = glows->length;
    resize_ColorGlows(glows, length);
    glow = int_min(255, glow + rarity_level(world, vox) * 30);
    for (int i = start; i < length; i++) {
        glows->value[i] = i >= length - count ? glow : 0;
    }
}

// a voxel of range moved by shift shades along it (its ends kept), others as they are
static inline byte block_shade_shift(byte voxel, byte2 range, int shift) {
    if (voxel < range.x || voxel > range.y) {
        return voxel;
    }
    const int v = voxel + shift;
    return v < range.x ? range.x : v > range.y ? range.y : v;
}

static inline void block_shade_at(VoxelNode* voxels, byte depth, byte3 p, byte2 range, int shift) {
    const byte voxel = getv_VoxelNode(voxels, depth, p);
    const byte shifted = block_shade_shift(voxel, range, shift);
    if (shifted != voxel) {
        set_VoxelNode(voxels, depth, p, shifted);
    }
}

// a node's sizes made for 16 voxels a side, times this for its depth (1 at 16, 2 at 32, 4 at 64)
static inline int block_node_scale(int length) {
    return int_max(1, length / 16);
}

static inline float block_node_unit(uint* random) {
    return (noise_rand(random) % 1000) / 1000.0f;
}

// a number from a place and a run's salt: the same for every voxel of a plate, a ring
static inline uint block_node_hash(uint salt, int a, int b, int c) {
    uint h = salt ^ (uint) a * 73856093u ^ (uint) b * 19349663u ^ (uint) c * 83492791u;
    return noise_rand(&h);
}

// the shades split in two (wood its rings below, its bark above): the lower half, the upper
static inline byte2 block_shades_lower(byte2 shades) {
    return (byte2) { shades.x, shades.y / 2 };
}

static inline byte2 block_shades_upper(byte2 shades) {
    return (byte2) { shades.y / 2 + 1, shades.y };
}
