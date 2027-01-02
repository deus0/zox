zox_tag(ModelShadesNode);       // the palette: VoxUniqueColors shades of Color (VoxColorRange), the fracture dark
zox_tag(ModelDarkNode);         // the palette's dark the vox's SecondaryColor (bricks' mortar)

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

// the palette's dark (after the shades) the vox's SecondaryColor: a mortar or crack colour of its own
static void block_node_dark(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    (void) run;
    (void) s;
    if (!zox_has(vox, SecondaryColor)) {
        return;
    }
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    const byte dark = block_vox_dark(world, vox);
    if (dark <= colors->length) {
        colors->value[dark - 1] = color_to_color_rgb(zox_getv(vox, SecondaryColor));
    }
}
