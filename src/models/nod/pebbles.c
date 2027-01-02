zox_tag(ModelPebblesNode);      // "count" stones, a greyed lighter colour added, darker rims ("secondary": of SecondaryColor)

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

static void block_draw_pebbles(ModelDraw* d) {
    ecs* world = d->world;
    const color fill = model_byte_input(d->s, zox_id(PinB)) ? zox_getv(d->vox, SecondaryColor) : zox_getv(d->vox, Color);
    const byte stone = block_pebble_colors(d->colors, color_to_color_rgb(fill));
    block_node_pebbles(d->voxels, d->depth, stone, model_byte_input(d->s, zox_id(PinA)), &d->random);
}
