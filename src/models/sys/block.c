// A block's vox from its graph (doc/plans/block_vox_nodes.md): its settings the vox's own components (Color,
//  SecondaryColor, Seed, VoxUniqueColors, VoxColorRange, RubbleHeight, RubbleCount)
//  - a palette node (shades, ramp) adds colours and keeps their range on its run (ModelRun range, dark): the
//    nodes after it use the latest (voronoi, noise, field, layer, border, tufts)
//  - furniture: a palette colour a node (tint, swatch), then a box a node, in u (a 16th of a block)
//  - a random state carried along the run's seed (seed ^ 0x9e3779b9 at first), as the old builders passed one
//    along: the same voxels

// the run's random state, seeded from its vox's at first
static inline uint block_node_random(ecs* world, const ModelRun* run, entity vox) {
    return run->seed ? (uint) run->seed : (uint) zox_getv(vox, Seed) ^ 0x9e3779b9u;
}

// a palette made by one shades node: its range and dark from the vox (block_patterns.c's); after more than one palette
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

static inline int block_shade_light(color_rgb c) {
    return c.r * 3 + c.g * 6 + c.b;
}

// darkest first, so a voxel a shade up its range is lighter
static void block_shades_sort(color_rgb* shades, byte count) {
    for (byte i = 1; i < count; i++) {
        const color_rgb c = shades[i];
        byte j = i;
        for (; j > 0 && block_shade_light(shades[j - 1]) > block_shade_light(c); j--) {
            shades[j] = shades[j - 1];
        }
        shades[j] = c;
    }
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

// the vox's Color times its "brightness" (none: as is); with "complement" its complement, the hue turned 180 +-30
//  (zox_srand of the vox's Seed), 20 more saturated, 10 brighter (a bed's blanket on its wood)
static void block_node_tint(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    color_rgb c = color_to_color_rgb(zox_getv(vox, Color));
    const float* brightness = stack_input(s, zox_id(PinA), zox_id(FloatValue));
    if (brightness) {
        color_rgb_multiply_float(&c, *brightness);
    }
    if (model_byte_input(s, zox_id(PinB))) {
        zox_srand(zox_getv(vox, Seed));
        c = hsv_to_color_rgb(hsv_shift(color_rgb_to_hsv(c), 180 + frand_range(-30, 30), 20, 10));
    }
    block_node_color(world, run, vox, c, model_byte_input(s, zox_id(PinC)));
}

// one of the palette's colours, lighter over 0 and darker under it, its hue turned and its colour stronger
static void block_node_tone(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    const byte of = model_byte_input(s, zox_id(PinA));
    if (!of || of > colors->length) {
        zox_loge("[tone] there's no colour %i before it", of);
        return;
    }
    const float light = limb_pin(s, zox_id(PinLight)), turn = limb_pin(s, zox_id(PinTurn)), more = limb_pin(s, zox_id(PinAmount));
    const float3 is = color_rgb_to_hsv(colors->value[of - 1]);
    block_node_color(world, run, vox, hsv_to_color_rgb((float3) { zox_fmod(is.x + turn + 360, 360), clampf(is.y * (1 + more), 0, 100),
        clampf(is.z * (1 + light), 0, 100) }), 0);
}

// a box node's voxels, lower up to upper, clipped to the cube: its Shape3Position and Shape3Size in u, a 16th of a
//  block, the cube "blocks" blocks a side; returns a block's voxels a side
static int block_box_bounds(ecs* world, const StackRun* s, byte depth, int3* lower, int3* upper) {
    const entity node = s->step->node;
    const int blocks = int_max(1, model_byte_input(s, zox_id(PinB)));
    const int length = octree_size(depth), block = length / blocks;
    const byte3 p = zox_getv(node, Shape3Position), size = zox_getv(node, Shape3Size);
    // u in voxels, scaled down under 16 voxels a block (depth 4's door, 8 a block), each side at least a voxel
    *lower = (int3) { p.x * block / 16, p.y * block / 16, p.z * block / 16 };
    *upper = (int3) { int_min(length, int_max(lower->x + 1, (p.x + size.x) * block / 16)),
        int_min(length, int_max(lower->y + 1, (p.y + size.y) * block / 16)),
        int_min(length, int_max(lower->z + 1, (p.z + size.z) * block / 16)) };
    return block;
}

// a box node's round shape (its "bulge" input), up its box from one end to the other, in voxels
typedef struct {
    float bulge;    // its middle's wider than its ends by this, under 0 it's a box
    float lean;     // it's tilted, further in z by this over its box's height, its ends square to it
} block_round;

// its middle in x and z where it's y high
static inline float2 block_round_middle(block_round round, int3 lower, int3 upper, int y) {
    const float at = (y + 0.5f - lower.y) / (upper.y - lower.y);
    return (float2) { (lower.x + upper.x) * 0.5f, (lower.z + upper.z - round.lean) * 0.5f + round.lean * at };
}

// how far along it p is, -1 its bottom end and 1 its top one: past them is out of it. Tilted, an end reaches its box by one edge
static inline float block_round_along(block_round round, int3 lower, int3 upper, int3 p) {
    const float high = (upper.y - lower.y) * 0.5f, wide = (upper.z - lower.z - round.lean) * 0.5f, slope = round.lean / (2 * high);
    const float y = p.y + 0.5f - lower.y - high, z = p.z + 0.5f - (lower.z + upper.z) * 0.5f;
    // a hair more, or one just at its end is in or out by rounding
    return (y + slope * z) / (fmaxf(0.5f, high * (1 + slope * slope) - wide * slope) + 0.001f);
}

static inline byte block_round_has(block_round round, int3 lower, int3 upper, int3 p) {
    const float up = block_round_along(round, lower, upper, p), narrow = round.bulge * up * up;
    const float2 middle = block_round_middle(round, lower, upper, p.y);
    const float x = (p.x + 0.5f - middle.x) / fmaxf(0.5f, (upper.x - lower.x) * 0.5f - narrow);
    const float z = (p.z + 0.5f - middle.y) / fmaxf(0.5f, (upper.z - lower.z - round.lean) * 0.5f - narrow);
    return fabsf(up) <= 1 && x * x + z * z <= 1;
}

// block a block's voxels a side
static inline block_round block_box_round(const StackRun* s, int block) {
    const byte* bulge = stack_input(s, zox_id(PinC), zox_id(ByteValue));
    return (block_round) { bulge ? *bulge * block / 16.0f : -1, model_byte_input(s, zox_id(PinD)) * block / 16.0f };
}

// a box of its "voxel", or a round one
static void block_node_box(ecs* world, const StackRun* s, entity vox) {
    const byte depth = zox_getv(vox, NodeDepth);
    int3 lower, upper;
    const block_round round = block_box_round(s, block_box_bounds(world, s, depth, &lower, &upper));
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    VoxelNode* voxels = zox_getm(vox, VoxelNode);
    const byte voxel = model_byte_input(s, zox_id(PinA));
    if (round.bulge < 0) {
        furniture_fill(voxels, depth, lower, upper, voxel);
    } else {
        for (int x = lower.x; x < upper.x; x++) for (int y = lower.y; y < upper.y; y++) for (int z = lower.z; z < upper.z; z++) {
            if (block_round_has(round, lower, upper, (int3) { x, y, z })) {
                set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
            }
        }
    }
    zox_octree_lock_end(write_lock);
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

// VoxUniqueColors shades of Color ("secondary": SecondaryColor), each times 1 +- VoxColorRange, then their dark;
//  its range is all but its last shade (the old builders')
static void block_node_shades(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const byte count = zox_has(vox, VoxUniqueColors) ? zox_getv(vox, VoxUniqueColors) : default_unique_colors;
    const float range = zox_has(vox, VoxColorRange) ? zox_getv(vox, VoxColorRange) : default_color_range;
    const color_rgb fill = color_to_color_rgb(model_byte_input(s, zox_id(PinB)) ? zox_getv(vox, SecondaryColor) : zox_getv(vox, Color));
    ColorRGBs* colors = block_node_palette(world, run, vox);
    const byte first = colors->length + 1;
    zox_srand(zox_getv(vox, Seed));
    for (int i = 0; i < count; i++) {
        add_to_ColorRGBs(colors, block_shade(fill, randf_range(1 - range, 1 + range)));
    }
    const byte sorted = model_byte_input(s, zox_id(PinA));
    if (sorted) {
        block_shades_sort(colors->value + first - 1, count);
    }
    block_shades_glow(world, model_byte_input(s, zox_id(PinC)), vox, colors->length, count);
    add_to_ColorRGBs(colors, block_shade(fill, fracture_dark_multiplier));
    // sorted: every shade, else all but the last (the old builders')
    model_run_range(run, (byte2) { first, first + count - 1 - !sorted });
    model_run_dark(run, colors->length);
}

// "steps" brightening steps of Color up to 1.3, from 1.3 less 2.2 times its VoxColorRange (0.34: 0.55; snow's less, near
//  white with little speckle), +-0.04, warm and cool by turns: sand's
static void block_node_ramp(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const byte count = int_max(2, model_byte_input(s, zox_id(PinA)));
    const float range = 2.2f * (zox_has(vox, VoxColorRange) ? zox_getv(vox, VoxColorRange) : default_color_range);
    const color_rgb fill = color_to_color_rgb(zox_getv(vox, Color));
    ColorRGBs* colors = block_node_palette(world, run, vox);
    const byte first = colors->length + 1;
    zox_srand(zox_getv(vox, Seed));
    for (byte i = 0; i < count; i++) {
        color_rgb c = fill;
        color_rgb_multiply_float(&c, 1.3f - range + range * i / (count - 1) + frand_range(-0.04f, 0.04f));
        if (i & 1) {
            c.r = int_min(255, c.r + 6);   // an int: 255 + 6 as a byte wrapped to 5 (green sand)
        } else {
            c.b = int_min(255, c.b + 6);
        }
        add_to_ColorRGBs(colors, c);
    }
    model_run_range(run, (byte2) { first, first + count - 1 });
    model_run_dark(run, first);
}

// a field of intertwined waves through the cube, each voxel its height on the range's colours: sand's
static void block_node_field(VoxelNode* voxels, byte depth, byte2 range) {
    const ushort size = octree_size(depth);
    const float turn = 6.28318530718f / size;
    ushort3 p;
    for (p.x = 0; p.x < size; p.x++) for (p.y = 0; p.y < size; p.y++) for (p.z = 0; p.z < size; p.z++) {
        const float x = turn * p.x, y = turn * p.y, z = turn * p.z;
        float f = sinf(x * 3 + cosf(z * 2)) + sinf(y * 4 + cosf(x * 3)) + sinf(z * 5 + cosf(y * 2));
        f += 0.7f * sinf(x + y + z) + 0.5f * cosf(2 * x - y + z) + 0.4f * sinf(3 * z - x);
        f = (f + 4.6f) / 9.2f;
        f = f < 0 ? 0 : f > 1 ? 1 : f;
        set_VoxelNode(voxels, depth, ushort3_to_byte3(p), range.x + (byte) (f * (range.y - range.x)));
    }
}

// a band over the top, its bottom a third down less up to 5 a column, of random shades in range: a grass top
static void block_node_layer(VoxelNode* voxels, byte depth, byte2 range, uint* random) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) {
        const byte bottom = length - length / 3 - noise_rand(random) % 6;
        for (p.y = bottom; p.y < length; p.y++) {
            set_voxel_safe(voxels, depth, ushort3_to_byte3(p), range.x + noise_rand(random) % (range.y - range.x));
        }
    }
}

// a voxel in range above or below a solid one outside it (not the dark): the dark, a seam between two layers
static void block_node_border(VoxelNode* voxels, byte depth, byte2 range, byte dark) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) for (p.y = 1; p.y < length - 1; p.y++) {
        const byte voxel = getv_VoxelNode(voxels, depth, ushort3_to_byte3(p));
        if (voxel < range.x || voxel > range.y) {
            continue;
        }
        const byte up = getv_VoxelNode(voxels, depth, byte3_up(ushort3_to_byte3(p)));
        const byte down = getv_VoxelNode(voxels, depth, byte3_down(ushort3_to_byte3(p)));
        if ((up && up != dark && (up < range.x || up > range.y)) ||
            (down && down != dark && (down < range.x || down > range.y))) {
            set_VoxelNode(voxels, depth, ushort3_to_byte3(p), dark);
        }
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

// bands across the cube 1 to 3 voxels deep, each a shade lighter, darker or as it is, their edges wavering a
//  voxel: layered rock and earth
static void block_node_strata(VoxelNode* voxels, byte depth, byte2 range, uint* random) {
    const ushort length = octree_size(depth);
    int shifts[length];
    for (int y = 0; y < length;) {
        const int shift = (int) (noise_rand(random) % 3) - 1;
        for (int k = 1 + noise_rand(random) % 3; k > 0 && y < length; k--, y++) {
            shifts[y] = shift;
        }
    }
    const uint waver = noise_rand(random);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) {
        const int lift = ((p.x + waver) / 3 + (p.z + (waver >> 8)) / 4) & 1;
        for (p.y = 0; p.y < length; p.y++) {
            block_shade_at(voxels, depth, ushort3_to_byte3(p), range, shifts[p.y + lift < length ? p.y + lift : p.y]);
        }
    }
}

// a stone's colour from a block's: greyed and lighter, its rim darker; added to the palette, the stone's voxel
static byte block_pebble_colors(ColorRGBs* colors, color_rgb fill) {
    const float grey = (fill.r * 3 + fill.g * 6 + fill.b) / 10.0f;
    color_rgb stone = {
        (byte) float_min(255, (fill.r * 0.4f + grey * 0.6f) * 1.2f),
        (byte) float_min(255, (fill.g * 0.4f + grey * 0.6f) * 1.2f),
        (byte) float_min(255, (fill.b * 0.4f + grey * 0.6f) * 1.2f) };
    color_rgb rim = stone;
    color_rgb_multiply_float(&rim, 0.65f);
    add_to_ColorRGBs(colors, rim);
    add_to_ColorRGBs(colors, stone);
    return colors->length;
}

// count stones 2 to 4 voxels wide in the solid voxels, a greyed lighter colour, their rims darker
static void block_node_pebbles(VoxelNode* voxels, byte depth, byte stone, byte count, uint* random) {
    const int length = octree_size(depth);
    for (byte i = 0; i < count; i++) {
        const int3 at = { noise_rand(random) % length, noise_rand(random) % length, noise_rand(random) % length };
        const int3 r = { 1 + noise_rand(random) % 2, 1 + noise_rand(random) % 2, 1 + noise_rand(random) % 2 };
        for (int x = -r.x; x <= r.x; x++) for (int y = -r.y; y <= r.y; y++) for (int z = -r.z; z <= r.z; z++) {
            const int3 q = { at.x + x, at.y + y, at.z + z };
            const float d = (float) (x * x) / (r.x * r.x) + (float) (y * y) / (r.y * r.y) + (float) (z * z) / (r.z * r.z);
            if (d > 1 || q.x < 0 || q.y < 0 || q.z < 0 || q.x >= length || q.y >= length || q.z >= length) {
                continue;
            }
            const byte3 p = { q.x, q.y, q.z };
            if (getv_VoxelNode(voxels, depth, p)) {
                set_VoxelNode(voxels, depth, p, d > 0.55f ? stone - 1 : stone);
            }
        }
    }
}

// count thin roots from the top down half the cube, wandering a voxel sideways now and then, the dark
static void block_node_roots(VoxelNode* voxels, byte depth, byte dark, byte count, uint* random) {
    const int length = octree_size(depth);
    for (byte i = 0; i < count && dark; i++) {
        int x = noise_rand(random) % length, z = noise_rand(random) % length;
        for (int y = length - 1; y >= length / 2; y--) {
            const byte3 p = { x, y, z };
            if (getv_VoxelNode(voxels, depth, p)) {
                set_VoxelNode(voxels, depth, p, dark);
            }
            const uint turn = noise_rand(random) % 6;
            x = turn == 0 && x > 0 ? x - 1 : turn == 1 && x < length - 1 ? x + 1 : x;
            z = turn == 2 && z > 0 ? z - 1 : turn == 3 && z < length - 1 ? z + 1 : z;
        }
    }
}

// lit from above: the top third a shade lighter, the bottom third a shade darker, a voxel under air lighter again
static void block_node_sun(VoxelNode* voxels, byte depth, byte2 range) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.z = 0; p.z < length; p.z++) for (p.y = 0; p.y < length; p.y++) {
        const byte open = p.y < length - 1 && !getv_VoxelNode(voxels, depth, byte3_up(ushort3_to_byte3(p)));
        block_shade_at(voxels, depth, ushort3_to_byte3(p), range, p.y * 3 / length - 1 + open);
    }
}

// each voxel of range a shade up or down, one in two as it is: fine grain
static void block_node_grain(VoxelNode* voxels, byte depth, byte2 range, uint* random) {
    const ushort length = octree_size(depth);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        const uint roll = noise_rand(random) % 4;
        block_shade_at(voxels, depth, ushort3_to_byte3(p), range, roll == 0 ? -1 : roll == 1 ? 1 : 0);
    }
}

// count veins (6 and up: one a face first) wandering over the cube's faces (where they're seen), steps each, a voxel or two deep, of the range's
//  shades; glint: each vein's end its lightest (the range's last, sorted shades)
static void block_node_veins(VoxelNode* voxels, byte depth, byte2 range, byte count, byte steps, byte glint, uint* random) {
    const int length = octree_size(depth);
    // as wide and long for any depth: made for 16 voxels a side, its strokes' radius and moves scaled up past it
    const int scale = int_max(1, length / 16);
    for (byte i = 0; i < count; i++) {
        // on a face, the first 6 one each: its axis held at that face, the others wander
        const byte face = i < 6 ? i : noise_rand(random) % 6, axis = face / 2, is_far = face % 2;
        int p[3] = { noise_rand(random) % length, noise_rand(random) % length, noise_rand(random) % length };
        p[axis] = is_far ? length - 1 : 0;
        for (byte step = 0; step < steps; step++) {
            // a stroke: the voxels within scale steps of it (a plus at 16 a side)
            for (int x = -scale; x <= scale; x++) for (int y = -scale; y <= scale; y++) for (int z = -scale; z <= scale; z++) {
                const int3 q = { p[0] + x, p[1] + y, p[2] + z };
                if (abs(x) + abs(y) + abs(z) > scale ||
                        q.x < 0 || q.y < 0 || q.z < 0 || q.x >= length || q.y >= length || q.z >= length) {
                    continue;
                }
                const byte3 b = { q.x, q.y, q.z };
                if (getv_VoxelNode(voxels, depth, b)) {
                    set_VoxelNode(voxels, depth, b, range.x + noise_rand(random) % (range.y - range.x + 1));
                }
            }
            for (byte k = 0; k < 3; k++) {
                if (k != axis) {
                    p[k] = int_clamp(p[k] + (int) (noise_rand(random) % (2 * scale + 1)) - scale, 0, length - 1);
                }
            }
        }
        const byte3 tip = { p[0], p[1], p[2] };
        if (glint && getv_VoxelNode(voxels, depth, tip)) {
            set_VoxelNode(voxels, depth, tip, range.y);
        }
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

// a stone: an ellipsoid of radii r at c, broken flat on the side of cut (each -1 to 1), of tone, a shade lighter on
//  top and darker below, set where it's air; heights: its columns' tops
static void block_rubble_stone(VoxelNode* voxels, byte depth, int3 c, int3 r, int3 cut, byte tone, byte2 range,
    int length, byte heights[length][length]) {
    for (int x = -r.x; x <= r.x; x++) for (int y = -r.y; y <= r.y; y++) for (int z = -r.z; z <= r.z; z++) {
        const int3 q = { c.x + x, c.y + y, c.z + z };
        const float d = (float) (x * x) / (r.x * r.x) + (float) (y * y) / (r.y * r.y) + (float) (z * z) / (r.z * r.z);
        const float side = (float) (x * cut.x) / r.x + (float) (y * cut.y) / r.y + (float) (z * cut.z) / r.z;
        if (d > 1.1f || side > 0.5f || q.x < 0 || q.y < 0 || q.z < 0 || q.x >= length || q.y >= length || q.z >= length ||
                getv_VoxelNode(voxels, depth, (byte3) { q.x, q.y, q.z })) {
            continue;
        }
        const int shade = tone + (y * 3 > r.y) - (y * 3 < -r.y);
        set_VoxelNode(voxels, depth, (byte3) { q.x, q.y, q.z }, int_clamp(shade, range.x, range.y));
        heights[q.x][q.z] = byte_max(heights[q.x][q.z], q.y + 1);
    }
}

// a step of gravity on a flat copy of the voxels (x, y, z: y up): each voxel, lowest first, falls if air's under it,
//  else slides down a diagonal (a random way first) if beside it and under that are air; 1 if any moved
static byte block_fall_step(byte* grid, int length, uint* random) {
    const int3 ways[4] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    byte moved = 0;
    for (int y = 1; y < length; y++) for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int at = (x * length + y) * length + z;
        if (!grid[at]) {
            continue;
        }
        int to = at - length;   // under it
        if (grid[to]) {
            to = -1;
            const byte first = noise_rand(random) % 4;
            for (byte k = 0; k < 4 && to < 0; k++) {
                const int3 w = ways[(first + k) % 4];
                const int nx = x + w.x, nz = z + w.z;
                const int side = (nx * length + y) * length + nz;
                if (nx >= 0 && nz >= 0 && nx < length && nz < length && !grid[side] && !grid[side - length]) {
                    to = side - length;
                }
            }
        }
        if (to >= 0) {
            grid[to] = grid[at];
            grid[at] = 0;
            moved = 1;
        }
    }
    return moved;
}

// the voxels fall and settle into heaps (a slope of 45 at most), as loose rubble would
static void block_node_fall(VoxelNode* voxels, byte depth, uint* random) {
    const int length = octree_size(depth);
    byte* grid = malloc(length * length * length);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        grid[(p.x * length + p.y) * length + p.z] = getv_VoxelNode(voxels, depth, ushort3_to_byte3(p));
    }
    for (int i = 0; i < length * 2 && block_fall_step(grid, length, random); i++) { }
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        set_VoxelNode(voxels, depth, ushort3_to_byte3(p), grid[(p.x * length + p.y) * length + p.z]);
    }
    free(grid);
}

// 2 or 3 piles of small broken stones on the floor (scaled), each stone dropped onto the column under its middle,
//  sunk into the pile, a tone each from range; then chips, a voxel or so of the dark or a shade, scattered around
static void block_node_rubble(VoxelNode* voxels, byte depth, byte2 range, byte dark, uint* random) {
    const int length = octree_size(depth), scale = block_node_scale(length);
    if (range.y < range.x + 2) {
        return;
    }
    fill_octree(voxels, 0, depth);   // air (a regenerate's old rubble gone)
    byte heights[length][length];
    memset(heights, 0, sizeof(heights));
    const int piles = 2 + noise_rand(random) % 2;
    for (int i = 0; i < piles; i++) {
        const int radius = (3 + noise_rand(random) % 4) * scale;
        const int x = noise_rand(random) % length, z = noise_rand(random) % length;
        const int stones = 3 + radius * radius / (2 * scale * scale);
        for (int k = 0; k < stones; k++) {
            const float angle = 6.2831853f * block_node_unit(random);
            const float out = radius * sqrtf(block_node_unit(random));
            const int sx = int_clamp(x + (int) (cosf(angle) * out), 0, length - 1);
            const int sz = int_clamp(z + (int) (sinf(angle) * out), 0, length - 1);
            const int wide = scale * (1 + noise_rand(random) % 2), deep = scale * (1 + noise_rand(random) % 2);
            const int3 r = { wide, int_max(1, int_min(wide, deep) * 2 / 3 + (int) (noise_rand(random) % 2)), deep };
            const int floor = heights[sx][sz];   // its middle's column's top
            const byte tone = range.x + 1 + noise_rand(random) % (range.y - range.x - 1);
            const int3 cut = { (int) (noise_rand(random) % 3) - 1, (int) (noise_rand(random) % 2), (int) (noise_rand(random) % 3) - 1 };
            if (floor < length / 3) {
                block_rubble_stone(voxels, depth, (int3) { sx, floor + (r.y + 1) / 2, sz }, r, cut, tone, range, length, heights);
            }
        }
    }
    const int chips = 4 + noise_rand(random) % 6, chip = int_max(1, scale / 2);
    for (int i = 0; i < chips; i++) {
        const int x = noise_rand(random) % (length - chip + 1), z = noise_rand(random) % (length - chip + 1);
        const byte voxel = noise_rand(random) % 2 ? dark : range.x + noise_rand(random) % (range.y - range.x + 1);
        for (int cx = x; cx < x + chip; cx++) for (int cz = z; cz < z + chip; cz++) for (int y = 0; y < chip; y++) {
            const byte3 p = { cx, heights[cx][cz] + y, cz };
            if (p.y < length && !getv_VoxelNode(voxels, depth, p)) {
                set_VoxelNode(voxels, depth, p, voxel);
            }
        }
    }
}

// rings about the y axis through the cube from its middle, 2 to 3 voxels wide (more at 32 and 64), wavering: each
//  ring light wood (the range's lightest two, a ring's own), its outer edge (late wood) its darkest two; the pith the
//  dark (the ends of a log, its sides under bark)
static void block_node_growth_rings(VoxelNode* voxels, byte depth, byte2 range, byte dark, uint* random) {
    const int length = octree_size(depth), scale = block_node_scale(length);
    float edges[64];
    byte rings = 0;
    for (float r = 0; rings < 64 && r < length; rings++) {
        r += 1.5f + scale * (0.5f + block_node_unit(random));
        edges[rings] = r;
    }
    const float wave = 6.28f * block_node_unit(random), wave2 = 6.28f * block_node_unit(random);
    const float middle = (length - 1) * 0.5f, line = float_max(1, scale * 0.5f);
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const float dx = x - middle, dz = z - middle, angle = atan2f(dz, dx);
        const float out = sqrtf(dx * dx + dz * dz), calm = float_min(1, out / (4 * scale));   // the middle round
        const float radius = out * (1 + 0.08f * calm * sinf(3 * angle + wave)) + 0.5f * scale * calm * sinf(5 * angle + wave2);
        byte ring = 0;
        while (ring < rings - 1 && edges[ring] <= radius) {
            ring++;
        }
        const byte late = radius > edges[ring] - line, pith = radius < 0.7f * scale;
        const byte tone = late ? range.x + (ring & 1) : range.y - (ring & 1);
        for (int y = 0; y < length; y++) {
            const byte jitter = noise_rand(random) % 5 == 0;
            const byte voxel = pith && dark ? dark : late ? tone + jitter : tone - jitter;
            set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
        }
    }
}

// a darker shade, its OKLCH lightness kept above floor (a dark wood's bark never near black)
static inline color_rgb block_shade_floor(const color_rgb fill, float factor, float floor) {
    const float lightness = color_rgb_to_oklch(fill).x;
    return lightness * factor >= floor || lightness <= floor ? block_shade(fill, factor) : block_shade(fill, floor / lightness);
}

// 3 bark shades of a colour, darker than its wood (block_shade: bluer and greyer), then its grooves' darker still
static byte2 block_bark_colors(ColorRGBs* colors, color_rgb fill) {
    const byte first = colors->length + 1;
    for (byte i = 0; i < 3; i++) {
        add_to_ColorRGBs(colors, block_shade_floor(fill, 0.42f + 0.1f * i, 0.3f + 0.04f * i));
    }
    add_to_ColorRGBs(colors, block_shade_floor(fill, 0.26f, 0.22f));
    return (byte2) { first, first + 3 };
}

// a side's bark plates across it: each 2 to 4 voxels wide (scaled) an id, a groove (0) a voxel or two between them
static void block_bark_plates(byte* plates, int length, int scale, uint* random) {
    byte id = 1;
    for (int u = 0; u < length; id++) {
        for (int w = scale * (2 + noise_rand(random) % 3); w > 0 && u < length; w--, u++) {
            plates[u] = id;
        }
        for (int w = int_max(1, scale / 2); w > 0 && u < length; w--, u++) {
            plates[u] = 0;
        }
    }
}

// bark on the 4 sides, a shell 1 to 6 thick (scaled): its plates (a bark shade each, a voxel a shade off now and
//  then, the shell under them the darkest) split by vertical grooves (bark's last) wavering sideways up the side, a
//  plate cracked across now and then
static void block_node_bark(VoxelNode* voxels, byte depth, byte2 bark, uint* random) {
    const int length = octree_size(depth), scale = block_node_scale(length), thick = int_max(1, scale * 3 / 2);
    byte plates[4][length];
    int shifts[4][length];
    for (byte side = 0; side < 4; side++) {
        block_bark_plates(plates[side], length, scale, random);
        for (int y = 0, shift = 0; y < length; y++) {
            const uint turn = noise_rand(random) % 6;
            shift = int_clamp(shift + (turn == 0) - (turn == 1), -2 * scale, 2 * scale);
            shifts[side][y] = shift;
        }
    }
    const uint salt = noise_rand(random);
    const int crack = 3 * scale;
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int in[4] = { x, length - 1 - x, z, length - 1 - z };
        byte side = 0;
        for (byte i = 1; i < 4; i++) {
            side = in[i] < in[side] ? i : side;
        }
        if (in[side] >= thick) {
            continue;
        }
        const int u = side < 2 ? z : x;
        for (int y = 0; y < length; y++) {
            const byte plate = plates[side][(u + shifts[side][y] + 4 * length) % length];
            const byte cracked = y % crack == 0 && block_node_hash(salt, side, plate, y / crack) % 5 == 0;
            byte voxel = bark.y;
            if (plate && !cracked) {
                const int jitter = noise_rand(random) % 4 == 0 ? (int) (noise_rand(random) % 3) - 1 : 0;
                const int tone = in[side] ? bark.x : bark.x + (int) (block_node_hash(salt, side, plate, -1) % 3) + jitter;
                voxel = int_clamp(tone, bark.x, bark.y - 1);
            }
            set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
        }
    }
}

// 4 shades of bone added, darkest first
static byte2 block_bone_colors(ColorRGBs* colors, color_rgb fill) {
    const byte first = colors->length + 1;
    for (byte i = 0; i < 4; i++) {
        add_to_ColorRGBs(colors, block_shade(fill, 0.76f + 0.08f * i));
    }
    return (byte2) { first, first + 3 };
}

// which voxels are bone, by their colours; the dark of its hollows added, its voxel (none without bone)
static byte block_bones_of(ColorRGBs* colors, byte* is_bone) {
    memset(is_bone, 0, 256);
    byte palest = 0;
    for (int i = 0; i < colors->length && i < 254; i++) {
        is_bone[i + 1] = model_color_is_bone(colors->value[i]);
        palest = is_bone[i + 1] ? i + 1 : palest;
    }
    if (!palest) {
        return 0;
    }
    add_to_ColorRGBs(colors, block_shade(colors->value[palest - 1], 0.25f));
    return colors->length;
}

static void block_node_voxels(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    uint random = block_node_random(world, run, vox);
    VoxelNode* voxels = zox_getm(vox, VoxelNode);
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    const byte depth = zox_getv(vox, NodeDepth);
    const byte2 range = run->palette & model_run_has_range ? run->range : (byte2) { 1, colors->length };
    const byte dark = run->palette & model_run_has_dark ? run->dark : 0;
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    if (zox_has(node, ModelVoronoiNode)) {
        voronoi3(voxels, depth, range, dark, model_byte_input(s, zox_id(PinA)), &random);
    } else if (zox_has(node, ModelNoiseNode)) {
        vnoise3(voxels, depth, range, dark, &random);
    } else if (zox_has(node, ModelErodeNode)) {
        for (byte side = 0; side < 6; side++) {
            if (side != direction_down) {
                vnoise3_spray_side(voxels, depth, 0, (byte2) { 1, 5 }, side, &random);
            }
        }
    } else if (zox_has(node, ModelFieldNode)) {
        block_node_field(voxels, depth, range);
    } else if (zox_has(node, ModelLayerNode)) {
        block_node_layer(voxels, depth, range, &random);
    } else if (zox_has(node, ModelBorderNode)) {
        block_node_border(voxels, depth, range, dark);
    } else if (zox_has(node, ModelStrataNode)) {
        block_node_strata(voxels, depth, range, &random);
    } else if (zox_has(node, ModelPebblesNode)) {
        const color fill = model_byte_input(s, zox_id(PinB)) ? zox_getv(vox, SecondaryColor) : zox_getv(vox, Color);
        const byte stone = block_pebble_colors(colors, color_to_color_rgb(fill));
        block_node_pebbles(voxels, depth, stone, model_byte_input(s, zox_id(PinA)), &random);
    } else if (zox_has(node, ModelRootsNode)) {
        block_node_roots(voxels, depth, dark, model_byte_input(s, zox_id(PinA)), &random);
    } else if (zox_has(node, ModelSunNode)) {
        block_node_sun(voxels, depth, range);
    } else if (zox_has(node, ModelGrainNode)) {
        block_node_grain(voxels, depth, range, &random);
    } else if (zox_has(node, ModelVeinsNode)) {
        const byte rarity = rarity_level(world, vox), count = model_byte_input(s, zox_id(PinA));
        block_node_veins(voxels, depth, range, count ? count : 6 + rarity * 2, 6 + rarity * 3, rarity >= 2, &random);
    } else if (zox_has(node, ModelTuftsNode)) {
        const byte height = zox_has(vox, RubbleHeight) ? zox_getv(vox, RubbleHeight) : 4;
        const uint count = zox_has(vox, RubbleCount) ? zox_getv(vox, RubbleCount) : 200;
        build_vox_tufts(voxels, depth, range, height, count, (uint) zox_getv(vox, Seed));
    } else if (zox_has(node, ModelCreepersNode)) {
        const ModelJoins alone = { .side = 4 };
        const int* edges = stack_input(s, zox_id(PinA), zox_id(IntValue));
        build_vox_creepers(voxels, depth, range, edges ? *edges : 0, zox_has(vox, ModelJoins) ? zox_get(vox, ModelJoins) : &alone, &random);
    } else if (zox_has(node, ModelBonesNode)) {
        const color* input = stack_input(s, zox_id(PinColor), zox_id(ColorValue));   // none: the vox's own
        build_vox_bones(voxels, depth, block_bone_colors(colors, color_to_color_rgb(input ? *input : zox_getv(vox, Color))), &random);
    } else if (zox_has(node, ModelDecayNode)) {
        byte is_bone[256];
        const byte hollow = block_bones_of(colors, is_bone);
        build_vox_decay(voxels, depth, is_bone, hollow, model_byte_input(s, zox_id(PinA)), &random);
    } else if (zox_has(node, ModelTossNode)) {
        build_vox_toss(voxels, depth, model_byte_input(s, zox_id(PinA)), &random);
    } else if (zox_has(node, ModelRubbleNode)) {
        block_node_rubble(voxels, depth, range, dark, &random);
    } else if (zox_has(node, ModelFallNode)) {
        block_node_fall(voxels, depth, &random);
    } else if (zox_has(node, ModelGrowthRingsNode)) {
        block_node_growth_rings(voxels, depth, range, dark, &random);
    } else if (zox_has(node, ModelBarkNode)) {
        block_node_bark(voxels, depth, block_bark_colors(colors, color_to_color_rgb(zox_getv(vox, Color))), &random);
    } else if (zox_block_outlines) {
        if (zox_block_outlines == 2) {
            add_to_ColorRGBs(colors, color_rgb_black);
        }
        vox_outlines(voxels, depth, colors, zox_block_outlines);
    }
    zox_octree_lock_end(write_lock);
    run->seed = random;
}

byte block_node(ecs* world, entity node) {
    return zox_has(node, ModelShadesNode) || zox_has(node, ModelRampNode) || zox_has(node, ModelVoronoiNode) ||
        zox_has(node, ModelNoiseNode) || zox_has(node, ModelErodeNode) || zox_has(node, ModelFieldNode) ||
        zox_has(node, ModelLayerNode) || zox_has(node, ModelBorderNode) || zox_has(node, ModelTuftsNode) ||
        zox_has(node, ModelStrataNode) || zox_has(node, ModelPebblesNode) || zox_has(node, ModelRootsNode) ||
        zox_has(node, ModelSunNode) || zox_has(node, ModelGrainNode) || zox_has(node, ModelVeinsNode) ||
        zox_has(node, ModelOutlineNode) || zox_has(node, ModelTintNode) || zox_has(node, ModelSwatchNode) || zox_has(node, ModelToneNode) ||
        zox_has(node, ModelBlockBoxNode) || zox_has(node, ModelRubbleNode) || zox_has(node, ModelGrowthRingsNode) ||
        zox_has(node, ModelBarkNode) || zox_has(node, ModelFallNode) || zox_has(node, ModelCreepersNode) ||
        zox_has(node, ModelBonesNode) || zox_has(node, ModelDecayNode) || zox_has(node, ModelTossNode);
}

// a block node's step on its run's vox: a palette (shades, ramp, tint, swatch), a box, or its voxels
void model_block_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    if (!zox_has(vox, VoxelNode) || !zox_has(vox, ColorRGBs)) {
        zox_loge("[block] model [%s] has no vox", zox_getn(vox));
    } else if (zox_has(node, ModelShadesNode)) {
        block_node_shades(world, run, s, vox);
    } else if (zox_has(node, ModelRampNode)) {
        block_node_ramp(world, run, s, vox);
    } else if (zox_has(node, ModelTintNode)) {
        block_node_tint(world, run, s, vox);
    } else if (zox_has(node, ModelToneNode)) {
        block_node_tone(world, run, s, vox);
    } else if (zox_has(node, ModelSwatchNode)) {
        const color* input = stack_input(s, zox_id(PinColor), zox_id(ColorValue));   // its model's own, else its graph's
        block_node_color(world, run, vox, color_to_color_rgb(input ? *input : color_white), model_byte_input(s, zox_id(PinA)));
    } else if (zox_has(node, ModelBlockBoxNode)) {
        block_node_box(world, s, vox);
    } else {
        block_node_voxels(world, run, s, vox);
    }
}
