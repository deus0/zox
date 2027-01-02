zox_tag(ModelRampNode);         // the palette: Count brightening steps of Color (sand)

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
