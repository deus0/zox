zox_tag(ModelVeinsNode);        // veins of the latest shades wandering over the faces ("count", 0: 6), more, longer, glinting for a rarer
                                //  vox (rarity_level: an ore's)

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

static void block_draw_veins(ModelDraw* d) {
    const byte rarity = rarity_level(d->world, d->vox), count = model_byte_input(d->s, zox_id(PinA));
    block_node_veins(d->voxels, d->depth, d->range, count ? count : 6 + rarity * 2, 6 + rarity * 3, rarity >= 2, &d->random);
}
