zox_tag(ModelMotifNode);        // a bold pattern over the cube, its palette its own (NodeMotif, gen/motifs.c: cobbles, columns, scales..)

// its palette, even shades of the vox's Color, the gaps', its SecondaryColor's and TertiaryColor's, then each voxel in its NodeMotif's pattern
static void block_motif_draw(ecs* world, ModelRun* run, const StackRun* s, entity vox, VoxelNode* voxels, byte depth, uint* random) {
    const BlockMotif* m = &zox_get(s->step->node, NodeMotif)->value;
    const color_rgb fill = color_to_color_rgb(zox_getv(vox, Color));
    const color_rgb second = zox_has(vox, SecondaryColor) ? color_to_color_rgb(zox_getv(vox, SecondaryColor)) : fill;
    const color_rgb third = zox_has(vox, TertiaryColor) ? color_to_color_rgb(zox_getv(vox, TertiaryColor)) : second;
    ColorRGBs* colors = block_node_palette(world, run, vox);
    const byte first = colors->length;
    for (byte i = 0; i < motif_shades; i++) {
        add_to_ColorRGBs(colors, block_shade(fill, 1 + m->contrast / 100.0f * (i * 2.0f / (motif_shades - 1) - 1)));
    }
    add_to_ColorRGBs(colors, block_shade(fill, m->dark / 100.0f));
    for (byte i = 0; i < motif_accents * 2; i++) {
        add_to_ColorRGBs(colors, block_shade(i < motif_accents ? second : third, 0.8f + 0.2f * (i % motif_accents)));
    }
    block_shades_glow(world, model_byte_input(s, zox_id(PinA)), vox, first + motif_gap + motif_accents, motif_accents);
    model_run_range(run, (byte2) { first + 1, first + motif_shades });
    model_run_dark(run, first + motif_gap);
    const ushort length = octree_size(depth);
    const float u = 16.0f / length;
    const uint salt = noise_rand(random);
    ushort3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        const float3 at = { (p.x + 0.5f) * u, (p.y + 0.5f) * u, (p.z + 0.5f) * u };
        set_VoxelNode(voxels, depth, ushort3_to_byte3(p), first + motif_voxel(m, at, salt, random));
    }
}

// a step of its own: it makes its palette as well as its voxels
static void block_node_motif(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    uint random = block_node_random(world, run, vox);
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    block_motif_draw(world, run, s, vox, zox_getm(vox, VoxelNode), zox_getv(vox, NodeDepth), &random);
    zox_octree_lock_end(write_lock);
    run->seed = random;
}
