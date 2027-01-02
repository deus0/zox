zox_tag(ModelTintNode);         // a colour: the vox's Color times its "brightness", or that one's "complement"
zox_tag(ModelToneNode);         // a colour: an earlier one of the palette's, lighter or darker, its hue turned
zox_tag(ModelSwatchNode);       // a colour: its input (PinColor), a graph variable its model sets its own of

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

static void block_node_swatch(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const color* input = stack_input(s, zox_id(PinColor), zox_id(ColorValue));   // its model's own, else its graph's
    block_node_color(world, run, vox, color_to_color_rgb(input ? *input : color_white), model_byte_input(s, zox_id(PinA)));
}
