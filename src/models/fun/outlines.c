// a shade of a colour by factor (0.5 to 1.5): its OKLCH lightness scaled, its hue toward blue as it darkens and toward
//  yellow as it lightens (painters' ramps, doc/plans/colors.md), not every channel scaled (a muddy ramp)
static inline color_rgb block_shade(const color_rgb fill, float factor) {
    float3 lch = color_rgb_to_oklch(fill);
    lch.x *= factor;
    lch.z = factor < 1 ? hue_toward(lch.z, 265, (1 - factor) * 40) : hue_toward(lch.z, 95, (factor - 1) * 30);
    lch.y *= factor < 1 ? 1 - (1 - factor) * 0.3f : 1;   // shadows a little greyer
    return oklch_to_color_rgb(lch);
}

// a block model's edge voxels by the Outlines setting: 2 (full) the one black its caller added last, 1 (half dark) each its own colour's
//  darker one, added once and only if an edge has it. A voxel is a byte: past 255 colours an edge keeps its own
void vox_outlines(VoxelNode *chunk, byte node_depth, ColorRGBs* colors, byte step) {
    short length = octree_size(node_depth);
    byte3 size = byte3_single(length);
    byte3 voxel_position;
    byte dark_of[256] = { 0 };   // a palette value (1 based) -> its darker voxel value (0: not made yet)
    for (voxel_position.x = 0; voxel_position.x < size.x; voxel_position.x++) {
        for (voxel_position.y = 0; voxel_position.y < size.y; voxel_position.y++) {
            for (voxel_position.z = 0; voxel_position.z < size.z; voxel_position.z++) {
                byte on_edges = byte3_on_edges(voxel_position, size);
                if (on_edges) {
                    byte value = getv_VoxelNode(chunk, node_depth, voxel_position);
                    if (!value) {
                        continue;
                    }
                    if (step == 1 && value <= colors->length) {
                        if (!dark_of[value] && colors->length < 255) {
                            add_to_ColorRGBs(colors, block_shade(colors->value[value - 1], fracture_dark_multiplier));
                            dark_of[value] = colors->length;
                        }
                        value = dark_of[value] ? dark_of[value] : value;
                    } else if (step == 2) {
                        value = colors->length;   // the black the caller added
                    }
                    if (!set_VoxelNode(chunk, node_depth, voxel_position, value)) {
                        zox_logw("Set Voxel Failure [%ix%ix%i]", voxel_position.x, voxel_position.x, voxel_position.z);
                    }
                }
            }
        }
    }
}
