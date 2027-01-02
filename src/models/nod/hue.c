zox_tag(ModelHueNode);          // the shades' upper half a hue of its own, each shade near it (flowers' petals)

// the shades' upper half the hue of tint (the vox's SecondaryColor: its realm's petals), else a random one, each shade
//  within 15 of it, its lightness and chroma near the tint's (OKLCH): flower petals
static void block_node_hue(ColorRGBs* colors, byte2 shades, const color* tint, uint* random) {
    const float3 base = tint ? color_rgb_to_oklch(color_to_color_rgb(*tint)) : (float3) { 0.72f, 0.16f, noise_rand(random) % 360 };
    for (byte k = shades.x; k <= shades.y && k <= colors->length; k++) {
        const float3 lch = {
            base.x + ((noise_rand(random) % 101) / 100.0f - 0.5f) * 0.16f,
            base.y * (0.8f + (noise_rand(random) % 41) / 100.0f),
            hue_wrap(base.z + (float) (noise_rand(random) % 31) - 15) };
        colors->value[k - 1] = oklch_to_color_rgb(lch);
    }
}

static void block_draw_hue(ModelDraw* d) {
    ecs* world = d->world;
    const byte tinted = zox_has(d->vox, SecondaryColor);  // its own, set where it's spawned (a realm's petals)
    const color tint = tinted ? zox_getv(d->vox, SecondaryColor) : color_white;
    block_node_hue(d->colors, block_shades_upper(block_vox_shades(world, d->vox)), tinted ? &tint : NULL, &d->random);
}
