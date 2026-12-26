// Uses a model node to fill with shape data

void process_node_model_generate_colors(
    ecs* world,
    entity vox,
    lint seed,
    color node_color,
    byte count,
    byte complement)
{
    if (!zox_valid(vox)) {
        return;
    }
    if (!zox_has(vox, ColorRGBs)) {
        zox_loge("[process_node_model_generate_colors] Vox [%s] has invalid components.", zox_get_name(vox));
        return;
    }
    color_rgb vcolor_rgb = color_to_color_rgb(node_color);
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    // the complement of the model's first colour (its base): the hue turned round, a seeded nudge to it, and its
    //  brightness the other way, so it always stands out (a cookie's chips on its dough), alien but readable
    if (complement && colors->length) {
        const float3 base = color_rgb_to_hsv(colors->value[0]);
        const uint s = (uint) seed * 2246822519u + 3266489917u;
        const float hue = zox_fmod(base.x + 180 + seed_rangef(s, -30, 30) + 360, 360);
        const float saturation = seed_rangef(s + 1, 45, 90);
        const float value = base.z > 50 ? seed_rangef(s + 2, 18, 38) : seed_rangef(s + 2, 70, 92);
        vcolor_rgb = color_to_color_rgb(hsv_to_color((float3) { hue, saturation, value }));
    }
    float2 crange = (float2) {
        1 - default_color_range,
        1 + default_color_range
    };
    // TODO: Reset colors at start of blueprint running
    // resize_ColorRGBs(colors, 0);
    for (byte i = 0; i < count; i++) {
        // shades from the seed, the same model the same colours (was zox_rand(), every run different)
        float m = seed_rangef((uint) seed + i * 7919u + 17u, crange.x, crange.y);
        color_rgb ucolor = vcolor_rgb;
        color_rgb_multiply_float(&ucolor, m);
        add_to_ColorRGBs(colors, ucolor);
    }
}

// a colors node: "count" shades of a colour (its "color", a seeded one from "low" to "high": hue in degrees, saturation
//  and value 0 to 100, or any seeded one)
void model_colors_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const ushort inner_seed_shift = 39393;
    const color* own = stack_input(s, zox_id(PinColor), zox_id(ColorValue));
    const float3* low = stack_input(s, zox_id(PinB), zox_id(Float3Value));
    const float3* high = stack_input(s, zox_id(PinC), zox_id(Float3Value));
    if (!run->seed) {
        run->seed = zox_has(vox, Seed) ? zox_getv(vox, Seed) : 0;
    }
    color node_color;
    if (own) {
        node_color = *own;
    } else if (low && high) {
        const uint seed = seed_rand((uint) run->seed + inner_seed_shift);
        run->seed = seed;
        node_color = hsv_to_color((float3) { zox_fmod(seed_rangef(seed, low->x, high->x) + 360, 360),
            seed_rangef(seed + 1, low->y, high->y), seed_rangef(seed + 2, low->z, high->z) });
    } else {
        node_color = seed_color(&run->seed, inner_seed_shift);
    }
    process_node_model_generate_colors(world, vox, run->seed, node_color, model_byte_input(s, zox_id(PinCount)),
        model_byte_input(s, zox_id(PinA)));
}
