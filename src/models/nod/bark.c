zox_tag(ModelBarkNode);         // bark shades added, a shell on the 4 sides of plates and vertical grooves (wood)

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

static void block_draw_bark(ModelDraw* d) {
    ecs* world = d->world;
    const byte2 bark = block_bark_colors(d->colors, color_to_color_rgb(zox_getv(d->vox, Color)));
    block_node_bark(d->voxels, d->depth, bark, &d->random);
}
