// the steps of a ground's nodes (fun/ground.c) and of a picture's parts (fun/parts.c). Lengths in pixels of the graph's own size
//  (texture_units), so one graph draws every size; "light" lightens a node's colour, or darkens it under 0
// how many of its graph's numbers are across a picture: the size it says, or 32
static float texture_units(const StackRun* run, entity e) {
    ecs* world = run->world;
    const entity graph = run->outer ? run->stack->graph : zox_get_link(world, e, NodeGraphLink);
    return graph && zox_has(graph, TextureSize) ? zox_getv(graph, TextureSize).x : texture_part_units;
}

static float texture_input_pixels(const StackRun* run, entity e, entity role, float fallback, int2 size) {
    return texture_input_float(run, role, fallback) * size.x / texture_units(run, e);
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

// how many tiles across and up a ground's picture is (TextureSpan): its counts are a tile's, its lengths 32nds of one
static byte texture_span(ecs* world, entity e) {
    return zox_has(e, TextureSpan) ? zox_getv(e, TextureSpan) : 1;
}

static void texture_cells_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const byte span = texture_span(run->world, e);
    const int2 tile = int2_divide1(size, span);
    draw_texture_cells(data->value, size, span * texture_input_byte(run, zox_id(PinCount), 3), texture_input_pixels(run, e, zox_id(PinWidth), 2, tile),
        texture_input_tone(run), texture_input_float(run, zox_id(PinAmount), 0.1f), texture_input_seed(run));
}

static void texture_specks_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const byte span = texture_span(run->world, e);
    const int2 tile = int2_divide1(size, span);
    draw_texture_specks(data->value, size, span * span * texture_input_byte(run, zox_id(PinCount), 4),
        int_max(1, texture_input_pixels(run, e, zox_id(PinWidth), 4, tile)), texture_input_tone(run), texture_input_seed(run));
}

static void texture_clouds_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const byte span = texture_span(run->world, e);
    const int count = span * int_max(1, texture_input_byte(run, zox_id(PinCount), 4));
    const float stretch = float_max(1, texture_input_float(run, zox_id(PinStretch), 1));
    const TextureCloud cloud = { texture_input_tone(run), texture_input_float(run, zox_id(PinCover), 1), texture_input_float(run, zox_id(PinSoft), 1),
        texture_input_float(run, zox_id(PinAmount), 0.3f) };
    draw_texture_clouds(data->value, size, (int2) { count, (int) (count * stretch) }, &cloud, texture_input_seed(run));
}

static void texture_scratches_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const byte span = texture_span(run->world, e);
    const int2 tile = int2_divide1(size, span);
    const TextureScratch scratch = { texture_input_tone(run), texture_input_pixels(run, e, zox_id(PinHang), 12, tile), texture_input_pixels(run, e, zox_id(PinWidth), 1, tile),
        texture_input_float(run, zox_id(PinTurn), 0), texture_input_float(run, zox_id(PinFan), 90), texture_input_float(run, zox_id(PinAmount), 0.5f) };
    draw_texture_scratches(data->value, size, span * span * texture_input_byte(run, zox_id(PinCount), 8), &scratch, texture_input_seed(run));
}

static void texture_ripples_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    draw_texture_ripples(data->value, size, texture_span(run->world, e) * texture_input_byte(run, zox_id(PinCount), 2),
        texture_input_float(run, zox_id(PinAmount), 0.07f), texture_input_seed(run));
}

static void texture_edge_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const int2 tile = int2_divide1(size, texture_span(run->world, e));
    draw_texture_edge(data->value, size, tile, texture_input_byte(run, zox_id(PinOpen), 0), texture_input_byte(run, zox_id(PinSides), 15),
        texture_input_pixels(run, e, zox_id(PinWidth), 2, tile), texture_input_pixels(run, e, zox_id(PinRagged), 1, tile), texture_input_tone(run),
        texture_input_float(run, zox_id(PinAmount), 0.1f), texture_input_seed(run));
}

static void texture_corners_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const int2 tile = int2_divide1(size, texture_span(run->world, e));
    draw_texture_corners(data->value, size, tile, texture_input_byte(run, zox_id(PinOpen), 0), texture_input_pixels(run, e, zox_id(PinRound), 7, tile));
}

static void texture_spill_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const int2 tile = int2_divide1(size, texture_span(run->world, e));
    const byte sides = texture_input_byte(run, zox_id(PinOpen), 0);
    if (sides) {
        draw_texture_spill(data->value, size, tile, sides, texture_input_pixels(run, e, zox_id(PinWidth), 0, tile),
            texture_input_pixels(run, e, zox_id(PinRagged), 5, tile), texture_input_seed(run));
    }
}

// a part's place, moved up whole pixels: a head that bobs keeps its shape
static float2 texture_input_place(const StackRun* run, entity e, int2 size) {
    const float unit = texture_units(run, e) / size.y;
    float2 place = texture_input_float2(run, zox_id(PinPosition), float2_zero);
    place.y += roundf(texture_input_float(run, zox_id(PinUp), 0) / unit) * unit;
    return place;
}
#include "curve.c"


static void texture_box_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const StackInput joint = stack_input_find(run, zox_id(PinOf));
    if (joint.source) {
        texture_box_joint_step(run, e, data, size, &joint);
        return;
    }
    const TexturePart part = create_texture_box(texture_input_place(run, e, size),
        texture_input_float2(run, zox_id(PinSize), float2_one), texture_input_float(run, zox_id(PinRound), 0));
    const color c = texture_input_tone(run);
    draw_texture_part(data->value, size, &part, c, c, texture_input_float(run, zox_id(PinAmount), 0), texture_units(run, e));
}

static void texture_limb_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const TexturePart part = create_texture_limb(texture_input_place(run, e, size),
        texture_input_float2(run, zox_id(PinSize), float2_one), texture_input_float(run, zox_id(PinTurn), 0),
        texture_input_float(run, zox_id(PinBend), 0), texture_input_float(run, zox_id(PinTip), 0), texture_input_float(run, zox_id(PinToe), 0));
    draw_texture_part(data->value, size, &part, texture_input_tone(run), texture_input_color(run, zox_id(PinTipColor), color_white),
        texture_input_float(run, zox_id(PinAmount), 0), texture_units(run, e));
}

