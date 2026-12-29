// the steps of a ground's nodes (fun/ground.c) and of a picture's parts (fun/parts.c). Lengths in 32nds of the picture
//  (texture_part_units), so one graph draws every size; "light" lightens a node's colour, or darkens it under 0
static float texture_input_pixels(const StackRun* run, entity role, float fallback, int2 size) {
    return texture_input_float(run, role, fallback) * size.x / texture_part_units;
}

static float2 texture_input_float2(const StackRun* run, entity role, float2 fallback) {
    const float2* value = stack_input(run, role, zox_id(Float2Value));
    return value ? *value : fallback;
}

static color texture_input_tone(const StackRun* run) {
    const color c = texture_input_color(run, zox_id(PinColor), color_white);
    return c.a ? texture_tone(c, texture_input_float(run, zox_id(PinLight), 0)) : c;
}

// a node's own seed from its "seed": two of a kind in a graph, both of the texture's, don't draw the same
static uint texture_input_seed(const StackRun* run) {
    byte place = 0;
    while (place < run->stack->count && run->stack->steps[place].node != run->step->node) {
        place++;
    }
    return seed_stream(texture_input_int(run, zox_id(PinSeed), 0), place);
}

static void texture_cells_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    draw_texture_cells(data->value, size, texture_input_byte(run, zox_id(PinCount), 3), texture_input_pixels(run, zox_id(PinWidth), 2, size),
        texture_input_tone(run), texture_input_float(run, zox_id(PinAmount), 0.1f), texture_input_seed(run));
}

static void texture_specks_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    draw_texture_specks(data->value, size, texture_input_byte(run, zox_id(PinCount), 4), int_max(1, texture_input_pixels(run, zox_id(PinWidth), 4, size)),
        texture_input_tone(run), texture_input_seed(run));
}

static void texture_ripples_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    draw_texture_ripples(data->value, size, texture_input_byte(run, zox_id(PinCount), 2), texture_input_float(run, zox_id(PinAmount), 0.07f),
        texture_input_seed(run));
}

static void texture_edge_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    draw_texture_edge(data->value, size, texture_input_byte(run, zox_id(PinOpen), 0), texture_input_byte(run, zox_id(PinSides), 15),
        texture_input_pixels(run, zox_id(PinWidth), 2, size), texture_input_pixels(run, zox_id(PinRagged), 1, size), texture_input_tone(run),
        texture_input_float(run, zox_id(PinAmount), 0.1f), texture_input_seed(run));
}

static void texture_corners_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    draw_texture_corners(data->value, size, texture_input_byte(run, zox_id(PinOpen), 0), texture_input_pixels(run, zox_id(PinRound), 7, size));
}

static void texture_box_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const TexturePart part = create_texture_box(texture_input_float2(run, zox_id(PinPosition), float2_zero),
        texture_input_float2(run, zox_id(PinSize), float2_one), texture_input_float(run, zox_id(PinRound), 0));
    const color c = texture_input_tone(run);
    draw_texture_part(data->value, size, &part, c, c, texture_input_float(run, zox_id(PinAmount), 0));
}

static void texture_limb_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const TexturePart part = create_texture_limb(texture_input_float2(run, zox_id(PinPosition), float2_zero),
        texture_input_float2(run, zox_id(PinSize), float2_one), texture_input_float(run, zox_id(PinTurn), 0),
        texture_input_float(run, zox_id(PinBend), 0), texture_input_float(run, zox_id(PinTip), 0), texture_input_float(run, zox_id(PinToe), 0));
    draw_texture_part(data->value, size, &part, texture_input_tone(run), texture_input_color(run, zox_id(PinTipColor), color_white),
        texture_input_float(run, zox_id(PinAmount), 0));
}

