// What a texture's file can say (nodes/io/lines.c reads it, doc/patterns/textures.md): the kinds of its nodes with their inputs, its size
//  - a node's number or colour is written as it is, or is the name of one the lines before it made (a wave, a roll, a pick)
//  - a colour is a pick of the realm's by name first, so it's another in each realm

// on's input role, read from a variable
static void texture_line_wire(ecs* world, const NodeLineAt* at, entity role, const char* name, entity variable) {
    spawn_node_input_named(world, at->on, role, name, variable, 0);
}

// a colour: one named before, a pick of the game's, or its numbers; into variable, 0 for numbers
static byte texture_line_color_of(ecs* world, const NodeLineAt* at, const char* text, entity* variable, color* is, char* expected, int size) {
    int length = snprintf(expected, size, "red,green,blue or one of ");
    *variable = find_node_line_variable(at, text, zox_id(ColorValue), expected + length, size - length);
    if (*variable) {
        return 1;
    }
    length += strlen(expected + length);
    length += snprintf(expected + length, length < size ? size - length : 0, ", a pick: ");
    const entity pick = length < size ? find_color_pick(world, text, expected + length, size - length) : 0;
    double numbers[3];
    if (pick) {
        *variable = node_line_variable(world, at, text, zox_id(ColorValue));
        if (*variable) {
            const entity e = *variable;
            zox_setv(e, ColorValue, color_white);
            zox_link(world, e, ValueLink, pick);
        }
        return *variable != 0;
    }
    if (!nodegraph_parse_values(text, numbers, 3, 0, UINT8_MAX, 1)) {
        return 0;
    }
    *is = (color) { numbers[0], numbers[1], numbers[2], 255 };
    return 1;
}

static byte texture_line_color_in(ecs* world, const NodeLineAt* at, entity role, const char* name, const char* text, char* expected, int size) {
    entity variable;
    color is;
    if (!strcmp(text, "none")) {
        texture_node_color(world, at->on, role, color_clear);
    } else if (!texture_line_color_of(world, at, text, &variable, &is, expected, size)) {
        return 0;
    } else if (variable) {
        texture_line_wire(world, at, role, name, variable);
    } else {
        texture_node_color(world, at->on, role, is);
    }
    return 1;
}

static byte texture_line_color(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_color_in(world, at, zox_id(PinColor), "color", text, expected, size);
}

static byte texture_line_tip_color(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_color_in(world, at, zox_id(PinTipColor), "tip_color", text, expected, size);
}

// a number or a wave's
static byte texture_line_number(ecs* world, const NodeLineAt* at, entity role, const char* name, const char* text, char* expected, int size) {
    double number;
    const int length = snprintf(expected, size, "a number or one of ");
    const entity variable = find_node_line_variable(at, text, zox_id(FloatValue), expected + length, size - length);
    if (variable) {
        texture_line_wire(world, at, role, name, variable);
        return 1;
    }
    if (!nodegraph_parse_values(text, &number, 1, -FLT_MAX, FLT_MAX, 0)) {
        return 0;
    }
    const entity pin = spawn_node_input_named(world, at->on, role, name, 0, 0);
    zox_setv(pin, FloatValue, number);
    return 1;
}

static byte texture_line_up(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_number(world, at, zox_id(PinUp), "up", text, expected, size);
}

static byte texture_line_turn(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_number(world, at, zox_id(PinTurn), "turn", text, expected, size);
}

static byte texture_line_side(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_number(world, at, zox_id(PinSide), "side", text, expected, size);
}

static byte texture_line_bend(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_number(world, at, zox_id(PinBend), "bend", text, expected, size);
}

// a roll's or a beat's, and what the texture says of itself: "odd" (a tile's odd one)
static byte texture_line_shown(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const int length = snprintf(expected, size, "odd or one of ");
    const entity variable = !strcmp(text, "odd") ? node_line_variable(world, at, text, zox_id(ByteValue)) :
        find_node_line_variable(at, text, zox_id(ByteValue), expected + length, size - length);
    if (variable) {
        texture_line_wire(world, at, zox_id(PinShown), "shown", variable);
    }
    return variable != 0;
}

// its own numbers, or the texture's own of that name
static byte texture_line_seed(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    snprintf(expected, size, "seed, the texture's own");
    const entity variable = strcmp(text, "seed") ? 0 : node_line_variable(world, at, text, zox_id(IntValue));
    if (variable) {
        texture_line_wire(world, at, zox_id(PinSeed), "seed", variable);
    }
    return variable != 0;
}

static byte texture_line_spilled(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    snprintf(expected, size, "spill, the sides it lies over another kind from");
    const entity variable = strcmp(text, "spill") ? 0 : node_line_variable(world, at, text, zox_id(ByteValue));
    if (variable) {
        texture_line_wire(world, at, zox_id(PinOpen), "spill", variable);
    }
    return variable != 0;
}

static byte texture_line_open(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    snprintf(expected, size, "open, the tile's own sides");
    const entity variable = strcmp(text, "open") ? 0 : node_line_variable(world, at, text, zox_id(ByteValue));
    if (variable) {
        texture_line_wire(world, at, zox_id(PinOpen), "open", variable);
    }
    return variable != 0;
}

// sides by name with commas between: left,right,bottom,top or all
static byte texture_line_sides(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    static const struct { const char* name; byte side; } names[] = { { "left", texture_open_left }, { "right", texture_open_right },
        { "bottom", texture_open_bottom }, { "top", texture_open_top }, { "all", 15 } };
    snprintf(expected, size, "left, right, bottom, top or all, commas between");
    byte sides = 0;
    for (const char* word = text; *word; word += strcspn(word, ","), word += *word == ',') {
        byte side = 0;
        for (byte i = 0; i < 5; i++) {
            side |= strcspn(word, ",") == strlen(names[i].name) && !strncmp(word, names[i].name, strlen(names[i].name)) ? names[i].side : 0;
        }
        if (!side) {
            return 0;
        }
        sides |= side;
    }
    const entity pin = spawn_node_input_named(world, at->on, zox_id(PinSides), "sides", 0, 0);
    zox_setv(pin, ByteValue, sides);
    return 1;
}

// a value node's own: the variable its label names, written as it runs (sys/values.c)
static byte texture_line_makes(ecs* world, const NodeLineAt* at, entity type, char* expected, int size) {
    const byte named = at->label[0] && !strchr(at->label, ' ');
    const entity variable = named ? node_line_variable(world, at, at->label, type) : 0;
    if (!variable) {
        snprintf(expected, size, "a name of one word before it, no other's");
        return 0;
    }
    texture_line_wire(world, at, zox_id(PinOut), "out", variable);
    return 1;
}

static byte texture_line_swing(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_number(world, at, zox_id(PinSwing), "swing", text, expected, size);
}

static int texture_line_commas(const char* text) {
    int count = text[0] != 0;
    for (; *text; text++) {
        count += *text == ',';
    }
    return count;
}

// a joint's places, x,y for each key pose
#define texture_line_keys 8
static byte texture_line_at(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    double numbers[texture_line_keys * 2];
    const int count = texture_line_commas(text);
    snprintf(expected, size, "a name before it, and x,y for each of its key poses, 1 to %i of them", texture_line_keys);
    if (count % 2 || count > texture_line_keys * 2 || !nodegraph_parse_values(text, numbers, count, -FLT_MAX, FLT_MAX, 0) ||
        !texture_line_makes(world, at, zox_id(Float2Value), expected, size)) {
        return 0;
    }
    for (int i = 0; i < count; i += 2) {
        const entity pin = spawn_node_input_named(world, at->on, zox_id(PinPosition), "at", 0, 0);
        zox_setv(pin, Float2Value, ((float2) { numbers[i], numbers[i + 1] }));
    }
    return 1;
}

// joints by name with commas between, least to most of them
static byte texture_line_joints(ecs* world, const NodeLineAt* at, entity role, const char* name, const char* text, int least, int most, char* expected, int size) {
    char word[32];
    const int count = texture_line_commas(text), length = snprintf(expected, size, "%i to %i of ", least, most);
    for (const char* from = text; *from; from += strcspn(from, ","), from += *from == ',') {
        snprintf(word, sizeof(word), "%.*s", (int) strcspn(from, ","), from);
        const entity joint = find_node_line_variable(at, word, zox_id(Float2Value), expected + length, size - length);
        if (!joint || count < least || count > most) {
            return 0;
        }
        texture_line_wire(world, at, role, name, joint);
    }
    return count > 0;
}

static byte texture_line_of(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_joints(world, at, zox_id(PinOf), "of", text, 1, 1, expected, size);
}

static byte texture_line_through(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_joints(world, at, zox_id(PinPosition), "through", text, 1, texture_curve_points - 1, expected, size);
}

static byte texture_line_head(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_joints(world, at, zox_id(PinPosition), "on", text, 1, 1, expected, size);
}

static byte texture_line_between(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_joints(world, at, zox_id(PinPosition), "between", text, 2, 2, expected, size) &&
        texture_line_makes(world, at, zox_id(Float2Value), expected, size);
}

// a width for each joint, the last for the rest
static byte texture_line_widths(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    double numbers[texture_curve_points];
    const int count = texture_line_commas(text);
    snprintf(expected, size, "1 to %i widths, commas between", texture_curve_points);
    if (count > texture_curve_points || !nodegraph_parse_values(text, numbers, count, 0, 128, 0)) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        const entity pin = spawn_node_input_named(world, at->on, zox_id(PinWidth), "width", 0, 0);
        zox_setv(pin, FloatValue, numbers[i]);
    }
    return 1;
}

static byte texture_line_wave(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_makes(world, at, zox_id(FloatValue), expected, size) &&
        texture_line_number(world, at, zox_id(PinAmount), "amount", text, expected, size);
}

static byte texture_line_beat(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_makes(world, at, zox_id(ByteValue), expected, size) &&
        texture_line_number(world, at, zox_id(PinA), "from", text, expected, size);
}

// a flow's name is its label, what plays it asks for it by (play_flow)
static byte texture_line_flow(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    double frames;
    snprintf(expected, size, "a name before it, and 1 to %i frames", texture_flow_most);
    const byte is = at->label[0] && nodegraph_parse_values(text, &frames, 1, 1, texture_flow_most, 1);
    if (is) {
        const entity pin = spawn_node_input_named(world, at->on, zox_id(PinCount), "frames", 0, 0);
        zox_setv(pin, ByteValue, (byte) frames);
    }
    return is;
}

static byte texture_line_roll(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_makes(world, at, zox_id(ByteValue), expected, size) &&
        texture_line_number(world, at, zox_id(PinA), "chance", text, expected, size);
}

static byte texture_line_swatch(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    entity from;
    color is = color_white;
    if (!texture_line_color_of(world, at, text, &from, &is, expected, size) || !texture_line_makes(world, at, zox_id(ColorValue), expected, size)) {
        return 0;
    }
    if (from) {
        texture_line_wire(world, at, zox_id(PinColor), "color", from);
    } else {
        texture_node_color(world, at->on, zox_id(PinColor), is);
    }
    return 1;
}

// colours by name with commas between
static byte texture_line_pick(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    char name[32];
    byte count = 0;
    for (const char* word = text; *word; word += strcspn(word, ","), word += *word == ',') {
        entity from;
        color is;
        snprintf(name, sizeof(name), "%.*s", (int) strcspn(word, ","), word);
        if (++count > texture_pick_most) {
            snprintf(expected, size, "at most %i colours", texture_pick_most);
            return 0;
        }
        if (!texture_line_color_of(world, at, name, &from, &is, expected, size) || !from) {
            return 0;
        }
        texture_line_wire(world, at, zox_id(PinColor), "from", from);
    }
    return texture_line_makes(world, at, zox_id(ColorValue), expected, size);
}

// a colour made before it
static byte texture_line_made(ecs* world, const NodeLineAt* at, entity role, const char* name, const char* text, char* expected, int size) {
    const entity variable = find_node_line_variable(at, text, zox_id(ColorValue), expected, size);
    if (variable) {
        texture_line_wire(world, at, role, name, variable);
    }
    return variable != 0;
}

// those like it aren't picked
static byte texture_line_unlike(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_made(world, at, zox_id(PinOf), "unlike", text, expected, size);
}

// the one nearest to it is, no seed
static byte texture_line_like(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return texture_line_made(world, at, zox_id(PinLike), "like", text, expected, size);
}

static byte texture_line_size(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    double pixels;
    snprintf(expected, size, "its pixels a side, 8 to 256");
    const byte is = nodegraph_parse_values(text, &pixels, 1, 8, 256, 1);
    if (is) {
        const entity e = at->graph;
        zox_setv(e, TextureSize, int2_single(pixels));
    }
    return is;
}

static byte texture_line_tile(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    snprintf(expected, size, "1 or 0");
    if (!strcmp(text, "1")) {
        zox_add(at->graph, TextureTile);
    }
    return !strcmp(text, "1") || !strcmp(text, "0");
}

static byte texture_line_for(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    TextureFor is = { 0 };
    snprintf(expected, size, "a word of at most %i letters, what it's a skin for", (int) sizeof(is.value) - 1);
    if (!text[0] || strlen(text) >= sizeof(is.value)) {
        return 0;
    }
    snprintf(is.value, sizeof(is.value), "%s", text);
    zox_set_ptr(at->graph, TextureFor, is);
    return 1;
}

// what's read by a function of its own
#define texture_line_set(name, value, flags, set) { name, NULL, tool_byte, value, flags, NULL, set }
#define texture_line_colored texture_line_set("color", NULL, node_line_needed, texture_line_color), { "light", &zox_id(PinLight), tool_float }
#define texture_line_seeded texture_line_set("seed", "seed", 0, texture_line_seed)
#define texture_line_if texture_line_set("shown", NULL, 0, texture_line_shown)
#define texture_line_count(value) { "count", &zox_id(PinCount), tool_byte, value }
#define texture_line_float(name, pin, value) { name, &zox_id(pin), tool_float, value }
#define texture_line_place(name, pin) { name, &zox_id(pin), tool_float2, NULL, node_line_needed }

static const NodeLineInput texture_line_first[] = { texture_line_set("size", "16", 0, texture_line_size), texture_line_set("tile", "0", 0, texture_line_tile),
    texture_line_set("for", NULL, 0, texture_line_for) };
static const NodeLineInput texture_line_fill[] = { texture_line_set("color", NULL, node_line_needed, texture_line_color) };
static const NodeLineInput texture_line_vary[] = { { "amount", &zox_id(PinAmount), tool_byte, "12" }, texture_line_seeded };
static const NodeLineInput texture_line_cells[] = { texture_line_colored, texture_line_count("3"), texture_line_float("width", PinWidth, "2"),
    texture_line_float("amount", PinAmount, "0.1"), texture_line_seeded, texture_line_if };
static const NodeLineInput texture_line_specks[] = { texture_line_colored, texture_line_count("4"), texture_line_float("width", PinWidth, "4"),
    texture_line_seeded, texture_line_if };
static const NodeLineInput texture_line_clouds[] = { texture_line_colored, texture_line_count("4"), texture_line_float("amount", PinAmount, "0.3"),
    texture_line_float("cover", PinCover, "1"), texture_line_float("soft", PinSoft, "1"), texture_line_float("stretch", PinStretch, "1"), texture_line_seeded, texture_line_if };
static const NodeLineInput texture_line_scratches[] = { texture_line_colored, texture_line_count("8"), texture_line_float("length", PinHang, "12"),
    texture_line_float("width", PinWidth, "1"), { "turn", &zox_id(PinTurn), tool_float, "0" }, texture_line_float("fan", PinFan, "90"), texture_line_float("amount", PinAmount, "0.5"),
    texture_line_seeded, texture_line_if };
static const NodeLineInput texture_line_ripples[] = { texture_line_count("2"), texture_line_float("amount", PinAmount, "0.07"), texture_line_seeded };
static const NodeLineInput texture_line_edge[] = { texture_line_colored, texture_line_set("sides", "all", 0, texture_line_sides),
    texture_line_float("width", PinWidth, "2"), texture_line_float("ragged", PinRagged, "1"), texture_line_float("amount", PinAmount, "0.1"),
    texture_line_set("open", "open", 0, texture_line_open), texture_line_seeded };
static const NodeLineInput texture_line_corners[] = { texture_line_float("round", PinRound, "7"), texture_line_set("open", "open", 0, texture_line_open) };
static const NodeLineInput texture_line_spill[] = { texture_line_float("ragged", PinRagged, "5"), texture_line_float("width", PinWidth, "0"),
    texture_line_set("over", "spill", 0, texture_line_spilled), texture_line_seeded };
static const NodeLineInput texture_line_box[] = { texture_line_colored, { "position", &zox_id(PinPosition), tool_float2 }, texture_line_set("on", NULL, 0, texture_line_of),
    { "offset", &zox_id(PinOffset), tool_float2 }, texture_line_float("shade", PinShade, NULL), { "ink", &zox_id(PinInk), tool_byte }, texture_line_place("size", PinSize),
    texture_line_float("round", PinRound, NULL), texture_line_float("amount", PinAmount, NULL), texture_line_set("up", NULL, 0, texture_line_up), texture_line_if };
static const NodeLineInput texture_line_limb[] = { texture_line_colored, texture_line_place("position", PinPosition), texture_line_place("size", PinSize),
    texture_line_set("turn", NULL, 0, texture_line_turn), texture_line_set("bend", NULL, 0, texture_line_bend), texture_line_float("tip", PinTip, NULL),
    texture_line_float("toe", PinToe, NULL), texture_line_set("tip_color", NULL, 0, texture_line_tip_color), texture_line_float("amount", PinAmount, NULL),
    texture_line_set("up", NULL, 0, texture_line_up), texture_line_if };
// a body
#define texture_line_cel texture_line_float("shade", PinShade, "0.35"), { "ink", &zox_id(PinInk), tool_byte, "0" }
#define texture_line_hangs texture_line_set("turn", NULL, 0, texture_line_turn), texture_line_set("swing", NULL, 0, texture_line_swing), \
    texture_line_float("lag", PinLag, "0.25"), texture_line_float("times", PinB, "1")
static const NodeLineInput texture_line_joint[] = { texture_line_set("at", NULL, node_line_needed, texture_line_at), texture_line_set("of", NULL, 0, texture_line_of),
    texture_line_float("times", PinB, "1"), texture_line_float("start", PinA, "0") };
static const NodeLineInput texture_line_knee[] = { texture_line_set("between", NULL, node_line_needed, texture_line_between),
    { "length", &zox_id(PinWidth), tool_float, NULL, node_line_needed }, texture_line_float("bow", PinBend, "1") };
static const NodeLineInput texture_line_curve[] = { texture_line_colored, texture_line_set("through", NULL, node_line_needed, texture_line_through),
    texture_line_set("width", NULL, node_line_needed, texture_line_widths), texture_line_float("corner", PinCorner, "0"), texture_line_cel,
    { "offset", &zox_id(PinOffset), tool_float2 }, texture_line_float("length", PinHang, NULL), texture_line_float("tip", PinTip, "1"), texture_line_hangs, texture_line_if };
static const NodeLineInput texture_line_hair[] = { texture_line_colored, texture_line_set("on", NULL, node_line_needed, texture_line_head),
    { "over", &zox_id(PinOver), tool_byte, "0" }, { "locks", &zox_id(PinCount), tool_byte, "5" }, texture_line_float("radius", PinRadius, "5"),
    texture_line_float("length", PinHang, "8"), texture_line_float("width", PinWidth, "4"), texture_line_float("fan", PinFan, "40"),
    texture_line_float("curl", PinCurl, "10"), texture_line_set("side", NULL, 0, texture_line_side), texture_line_cel, texture_line_hangs, texture_line_seeded, texture_line_if };
static const NodeLineInput texture_line_leaves[] = { texture_line_colored, texture_line_set("on", NULL, node_line_needed, texture_line_head),
    { "offset", &zox_id(PinOffset), tool_float2 }, texture_line_place("size", PinSize), texture_line_count("60"), texture_line_float("width", PinWidth, "4"),
    texture_line_float("shade", PinShade, "0.35"), texture_line_seeded, texture_line_if };
static const NodeLineInput texture_line_graph[] = { texture_line_set("color", NULL, 0, texture_line_color), { "offset", &zox_id(PinOffset), tool_float2 },
    texture_line_float("scale", PinAmount, NULL), { "over", &zox_id(PinOver), tool_byte }, texture_line_if };
static const NodeLineInput texture_line_outline[] = { texture_line_set("color", NULL, node_line_needed, texture_line_color) };
// values
static const NodeLineInput texture_line_swatches[] = { texture_line_set("color", NULL, node_line_needed, texture_line_swatch) };
static const NodeLineInput texture_line_picks[] = { texture_line_set("from", NULL, node_line_needed, texture_line_pick),
    texture_line_set("unlike", NULL, 0, texture_line_unlike), texture_line_set("like", NULL, 0, texture_line_like), texture_line_float("lean", PinAmount, NULL), texture_line_seeded };
static const NodeLineInput texture_line_rolls[] = { texture_line_set("chance", NULL, node_line_needed, texture_line_roll), texture_line_seeded };
static const NodeLineInput texture_line_flows[] = { texture_line_set("frames", NULL, node_line_needed, texture_line_flow),
    texture_line_float("rate", PinB, "0"), texture_line_float("stride", PinC, "0"), texture_line_float("once", PinA, "0") };
static const NodeLineInput texture_line_waves[] = { texture_line_set("amount", NULL, node_line_needed, texture_line_wave),
    texture_line_float("start", PinA, "0"), texture_line_float("times", PinB, "1"), texture_line_float("middle", PinC, "0") };
static const NodeLineInput texture_line_beats[] = { texture_line_set("from", NULL, node_line_needed, texture_line_beat),
    { "to", &zox_id(PinB), tool_float, NULL, node_line_needed } };

// a file's node: its steps draw on the texture whatever its pins, so it has none for it (nothing made in an observer can be read to wire them)
static entity texture_line_node(ecs* world, entity kind) {
    const entity e = spawn_node_leaf(world, prefab_node);
    char word[32];
    node_kind_word(world, kind, word, sizeof(word));
    zox_add_id(e, kind);
    set_ZoxName(world, e, word);
    return e;
}

#define texture_line(kind, list) { &zox_id(kind), { &zox_id(TextureGraph), list, sizeof(list) / sizeof(*list) } }

void set_texture_lines(ecs* world) {
    const struct { entity* kind; NodeLine line; } kinds[] = {
        { &zox_id(TextureGraph), { &zox_id(TextureGraph), texture_line_first, sizeof(texture_line_first) / sizeof(*texture_line_first), .word = "texture", .begin = texture_graph, .node = texture_line_node,
            .end = "output" } },
        { &zox_id(TextureOutputNode), { &zox_id(TextureGraph) } },
        texture_line(FillNode, texture_line_fill), texture_line(VaryNode, texture_line_vary), texture_line(OutlineNode, texture_line_outline),
        texture_line(TextureCellsNode, texture_line_cells), texture_line(TextureSpecksNode, texture_line_specks),
        texture_line(TextureCloudsNode, texture_line_clouds), texture_line(TextureScratchesNode, texture_line_scratches),
        texture_line(TextureRipplesNode, texture_line_ripples), texture_line(TextureEdgeNode, texture_line_edge),
        texture_line(TextureSpillNode, texture_line_spill),
        texture_line(TextureCornersNode, texture_line_corners), texture_line(TextureBoxNode, texture_line_box),
        texture_line(TextureLimbNode, texture_line_limb), texture_line(TextureSwatchNode, texture_line_swatches),
        texture_line(TextureJointNode, texture_line_joint), texture_line(TextureKneeNode, texture_line_knee),
        texture_line(TextureCurveNode, texture_line_curve), texture_line(TextureHairNode, texture_line_hair),
        texture_line(TextureLeavesNode, texture_line_leaves),
        texture_line(TexturePickNode, texture_line_picks), texture_line(TextureRollNode, texture_line_rolls),
        texture_line(NodeGraphNode, texture_line_graph),
        texture_line(TextureFlowNode, texture_line_flows), texture_line(TextureWaveNode, texture_line_waves),
        texture_line(TextureBeatNode, texture_line_beats) };
    for (size_t i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        zox_set_ptr(*kinds[i].kind, NodeLine, kinds[i].line);
    }
}

// a file's texture graph by its name, 0 if there's none
entity find_texture_graph(ecs* world, const char* name) {
    entity_array_d* graphs = zox_each_collect(world, zox_id(TextureGraph));
    entity found = 0;
    for (size_t i = 0; i < graphs->size; i++) {
        const char* named = zox_get(graphs->data[i], ZoxName)->value;
        found = !strcmp(named, name) || name_is(name, named) ? graphs->data[i] : found;
    }
    dispose_entity_array_d(graphs);
    return found;
}

// of the textures for a purpose the one a theme's things have: by its seed and their names, so one more file moves only the themes that take it. 0 if none is for that
entity find_texture_for(ecs* world, const char* purpose, lint seed) {
    entity_array_d* graphs = zox_each_collect(world, zox_id(TextureFor));
    entity found = 0;
    uint highest = 0;
    for (size_t i = 0; i < graphs->size; i++) {
        const entity graph = graphs->data[i];
        const uint rank = (uint) seed_of(seed, zox_get(graph, ZoxName)->value, 0);
        if (!strcmp(zox_get(graph, TextureFor)->value, purpose) && (!found || rank > highest)) {
            found = graph;
            highest = rank;
        }
    }
    dispose_entity_array_d(graphs);
    return found;
}
