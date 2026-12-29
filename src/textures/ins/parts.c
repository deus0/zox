// the kinds of a ground's nodes and of a picture's parts (sys/parts.c), a new one with what's worth changing
typedef struct {
    entity role;
    char is;            // a float, a byte, a 2 of floats, a colour, an int
    float2 value;
} TexturePin;

static entity spawn_texture_pins(ecs* world, entity tag, const TexturePin* pins, byte count) {
    const entity node = spawn_texture_graph_step(world, tag, 0);
    for (byte i = 0; i < count; i++) {
        const entity pin = spawn_node_input(world, node, pins[i].role, 0, 0);
        const float2 value = pins[i].value;
        if (pins[i].is == 'f') {
            zox_setv(pin, FloatValue, value.x);
        } else if (pins[i].is == 'b') {
            zox_setv(pin, ByteValue, (byte) value.x);
        } else if (pins[i].is == '2') {
            zox_setv(pin, Float2Value, value);
        } else if (pins[i].is == 'c') {
            zox_setv(pin, ColorValue, color_white);
        } else {
            zox_setv(pin, IntValue, (int) value.x);
        }
    }
    return node;
}

static entity spawn_texture_cells_default(ecs* world) {
    return spawn_texture_pins(world, zox_id(CellsNode), (TexturePin[]) { { zox_id(PinCount), 'b', { 3 } }, { zox_id(PinWidth), 'f', { 2 } },
        { zox_id(PinColor), 'c' }, { zox_id(PinAmount), 'f', { 0.1f } }, { zox_id(PinSeed), 'i' } }, 5);
}

static entity spawn_texture_specks_default(ecs* world) {
    return spawn_texture_pins(world, zox_id(SpecksNode), (TexturePin[]) { { zox_id(PinCount), 'b', { 4 } }, { zox_id(PinWidth), 'f', { 4 } },
        { zox_id(PinColor), 'c' }, { zox_id(PinSeed), 'i' } }, 4);
}

static entity spawn_texture_ripples_default(ecs* world) {
    return spawn_texture_pins(world, zox_id(RipplesNode), (TexturePin[]) { { zox_id(PinCount), 'b', { 2 } }, { zox_id(PinAmount), 'f', { 0.07f } },
        { zox_id(PinSeed), 'i' } }, 3);
}

static entity spawn_texture_edge_default(ecs* world) {
    return spawn_texture_pins(world, zox_id(EdgeNode), (TexturePin[]) { { zox_id(PinOpen), 'b', { 15 } }, { zox_id(PinSides), 'b', { 15 } },
        { zox_id(PinWidth), 'f', { 2 } }, { zox_id(PinRagged), 'f', { 1 } }, { zox_id(PinColor), 'c' }, { zox_id(PinSeed), 'i' } }, 6);
}

static entity spawn_texture_corners_default(ecs* world) {
    return spawn_texture_pins(world, zox_id(CornersNode), (TexturePin[]) { { zox_id(PinOpen), 'b', { 15 } }, { zox_id(PinRound), 'f', { 7 } } }, 2);
}

static entity spawn_texture_box_default(ecs* world) {
    return spawn_texture_pins(world, zox_id(TextureBoxNode), (TexturePin[]) { { zox_id(PinPosition), '2', { 12, 8 } },
        { zox_id(PinSize), '2', { 8, 8 } }, { zox_id(PinRound), 'f', { 2 } }, { zox_id(PinColor), 'c' }, { zox_id(PinAmount), 'f', { 0.15f } } }, 5);
}

static entity spawn_texture_limb_default(ecs* world) {
    return spawn_texture_pins(world, zox_id(TextureLimbNode), (TexturePin[]) { { zox_id(PinPosition), '2', { 16, 16 } },
        { zox_id(PinSize), '2', { 4, 8 } }, { zox_id(PinTurn), 'f' }, { zox_id(PinBend), 'f' }, { zox_id(PinColor), 'c' } }, 5);
}

void add_texture_part_kinds(ecs* world) {
    const struct { const char* name; entity tag; node_kind_spawn spawn; texture_step_draw draw; } kinds[] = {
        { "cells", zox_id(CellsNode), spawn_texture_cells_default, texture_cells_step },
        { "specks", zox_id(SpecksNode), spawn_texture_specks_default, texture_specks_step },
        { "ripples", zox_id(RipplesNode), spawn_texture_ripples_default, texture_ripples_step },
        { "edge", zox_id(EdgeNode), spawn_texture_edge_default, texture_edge_step },
        { "corners", zox_id(CornersNode), spawn_texture_corners_default, texture_corners_step },
        { "box", zox_id(TextureBoxNode), spawn_texture_box_default, texture_box_step },
        { "limb", zox_id(TextureLimbNode), spawn_texture_limb_default, texture_limb_step } };
    for (byte i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        add_graph_node_kind(kinds[i].name, zox_id(TextureGraph), kinds[i].spawn);
        add_texture_step(kinds[i].tag, kinds[i].draw);
    }
}
