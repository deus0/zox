// What a graph's file can say of a model (nodes/io/lines.c reads it, doc/patterns/blocks.md): the kinds of its nodes with their inputs, and what the
//  model is for, a block, an item or neither
//  - the one list of the model nodes: the nodegraph tool's --schema and its checks are of it too
static const char* const model_surface_words[] = {
    [surface_wood] = "wood", [surface_staves] = "staves", [surface_rings] = "rings", [surface_metal] = "metal", [surface_cloth] = "cloth",
    [surface_straw] = "straw", [surface_clay] = "clay", [surface_end] = NULL
};
static const char* const model_body_words[] = {
    [body_none] = "none", [body_hips] = "hips", [body_waist] = "waist", [body_chest] = "chest", [body_neck] = "neck", [body_head] = "head",
    [body_shoulder] = "shoulder", [body_upper_arm] = "upper_arm", [body_forearm] = "forearm", [body_hand] = "hand", [body_thigh] = "thigh",
    [body_shin] = "shin", [body_foot] = "foot", [body_hair] = "hair", [body_end] = NULL
};
static const char* const model_group_words[] = {
    [group_none] = "none", [group_face] = "face", [group_neck] = "neck", [group_chest] = "chest", [group_bust] = "bust", [group_shoulder] = "shoulder",
    [group_arm_front] = "arm_front", [group_arm_back] = "arm_back", [group_forearm] = "forearm", [group_hand] = "hand", [group_back] = "back", [group_side] = "side",
    [group_belly] = "belly", [group_seat] = "seat", [group_hip] = "hip", [group_thigh_front] = "thigh_front", [group_thigh_inner] = "thigh_inner",
    [group_thigh_back] = "thigh_back", [group_calf_front] = "calf_front", [group_calf_back] = "calf_back", [group_foot] = "foot", [group_end] = NULL
};
static const char* const model_switch_words[] = { "0", "1", NULL };
static const char* const wear_part_words[] = { "nothing", "chest", "hips", "arms", "legs", NULL };       // wear/fun/parts.c's
static const char* const wear_weave_words[] = { "plain", "twill", "knit", "rib", NULL };
static const char* const wear_end_words[] = { "low", "high", NULL };

// the pick called text; a build with no game has none (a module's tool or test): any word is one there, its colour white
static byte model_line_pick(ecs* world, const char* text, entity* pick, char* expected, int size) {
    *pick = find_color_pick(world, text, expected, size);
    return *pick || (!expected[0] && isalpha((unsigned char) text[0]));
}

// a node's colour: the theme's by its pick's name, a variable of the graph each model sets its own of, called by the line's label; or its own numbers
static byte model_line_color(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const int length = snprintf(expected, size, "red,green,blue or a pick: ");
    entity pick;
    double numbers[3];
    if (model_line_pick(world, text, &pick, expected + length, size - length)) {
        const entity variable = spawn_node_variable(world, at->graph, at->label[0] ? at->label : text);
        zox_setv(variable, ColorValue, color_white);
        if (pick) {
            zox_link(world, variable, ValueLink, pick);
        }
        spawn_node_input_named(world, at->on, zox_id(PinColor), "color", variable, 0);
        return 1;
    }
    if (!nodegraph_parse_values(text, numbers, 3, 0, UINT8_MAX, 1)) {
        return 0;
    }
    const entity pin = spawn_node_input_named(world, at->on, zox_id(PinColor), "color", 0, 0);
    zox_setv(pin, ColorValue, ((color) { numbers[0], numbers[1], numbers[2], 255 }));
    return 1;
}

// the graph's own colour, its tints': a pick, each model's a little off it by its seed
static byte model_line_fill(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const int length = snprintf(expected, size, "a pick: ");
    entity pick;
    const byte is = model_line_pick(world, text, &pick, expected + length, size - length);
    if (pick) {
        zox_link(world, at->graph, ValueLink, pick);
    }
    return is;
}

// a material's sound by its name's first word (wood of "wood smash"), NULL if none is
static const SoundEffect* model_line_sound(const SoundEffect* const* sounds, int count, const char* text, char* expected, int size) {
    int length = 0;
    for (int i = 0; i < count; i++) {
        const int word = strcspn(sounds[i]->name, " ");
        if ((int) strlen(text) == word && !strncmp(sounds[i]->name, text, word)) {
            return sounds[i];
        }
        length += snprintf(expected + length, length < size ? size - length : 0, "%s%.*s", i ? ", " : "", word, sounds[i]->name);
    }
    return NULL;
}

static byte model_line_hit(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const SoundEffect* sound = model_line_sound(hit_sounds, hit_sounds_count, text, expected, size);
    if (sound) {
        link_hit_sound(world, at->graph, at->graph, sound);
    }
    return sound != NULL;
}

static byte model_line_smash(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const SoundEffect* sound = model_line_sound(break_sounds, break_sounds_count, text, expected, size);
    if (sound) {
        zox_add(at->graph, BlockSmash);
        link_break_sound(world, at->graph, at->graph, sound);
    }
    return sound != NULL;
}

// a list of numbers, a pin of input's role each in their order: a flesh's rings, as a texture's curve's widths
static byte model_line_list(ecs* world, const NodeLineAt* at, entity role, const char* name, const char* text, int most, char* expected, int size) {
    double numbers[flesh_rings];
    int count = 1;
    for (const char* c = text; *c; c++) {
        count += *c == ',';
    }
    snprintf(expected, size, "1 to %i numbers, commas between", most);
    if (count > most || !nodegraph_parse_values(text, numbers, count, -1000, 1000, 0)) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        const entity pin = spawn_node_input_named(world, at->on, role, name, 0, 0);
        zox_setv(pin, FloatValue, numbers[i]);
    }
    return 1;
}

static byte model_line_width(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinWidth), "width", text, flesh_rings, expected, size);
}

static byte model_line_depth(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinDepth), "depth", text, flesh_rings, expected, size);
}

static byte model_line_push(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinPush), "push", text, flesh_rings, expected, size);
}

static byte model_line_at(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinStart), "at", text, 2, expected, size);
}

static byte model_line_bow(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinBow), "bow", text, 3, expected, size);
}

static byte model_line_jaw(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinJaw), "jaw", text, 2, expected, size);
}

static byte model_line_jaw_at(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinJawAt), "jaw_at", text, 2, expected, size);
}

static byte model_line_jaw_push(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinJawPush), "jaw_push", text, 2, expected, size);
}

static byte model_line_ends(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinEnds), "ends", text, 2, expected, size);
}

static byte model_line_hips_at(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinHipsAt), "hips_at", text, 2, expected, size);
}

static byte model_line_aside(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return model_line_list(world, at, zox_id(PinAside), "aside", text, flesh_rings, expected, size);
}

// a block's tag, for the code that looks for its kind (a town's jars: BlockClayPot)
static byte model_line_tag(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    char path[96];
    snprintf(path, sizeof(path), "blocks.%s", text);
    const entity tag = zox_lookup(world, path);
    snprintf(expected, size, "a tag of the blocks module, as BlockClayPot (src/blocks/com/_.c)");
    if (!tag || zox_id_size(tag)) {
        return 0;
    }
    zox_link(world, at->graph, BlockKindLink, tag);
    return 1;
}

// a thing for a home, decor=1
static byte model_line_decor(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const byte is = !strcmp(text, "1");
    snprintf(expected, size, "0 or 1");
    zox_set_tag(at->graph, BlockDecor, is);
    return is || !strcmp(text, "0");
}

// where a cloth is worn, for a realm to make an item of it: a gear slot's name, its spaces _
static void model_line_slot_name(byte slot, char* text, int size) {
    snprintf(text, size, "%s", slot_type_name(slot));
    for (char* c = text; *c; c++) {
        *c = *c == ' ' ? '_' : tolower((unsigned char) *c);
    }
}

static byte model_line_slot(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    int length = 0;
    for (byte slot = zox_slot_hat; slot <= zox_slot_face; slot++) {
        char name[32];
        model_line_slot_name(slot, name, sizeof(name));
        if (!strcmp(name, text)) {
            zox_setv(at->graph, SlotType, slot);
            return 1;
        }
        length += snprintf(expected + length, length < size ? size - length : 0, "%s%s", length ? ", " : "", name);
    }
    return 0;
}

// the same written back
static byte model_line_link_name(ecs* world, entity to, char* text, int size) {
    return zox_valid(to) && snprintf(text, size, "%s", zox_get(to, ZoxName)->value) > 0;
}

static byte model_line_fill_text(ecs* world, entity graph, char* text, int size) {
    return model_line_link_name(world, zox_get_link(world, graph, ValueLink), text, size);
}

static byte model_line_sound_text(ecs* world, entity sound, char* text, int size) {
    if (!zox_valid(sound)) {
        return 0;
    }
    snprintf(text, size, "%s", zox_get(sound, SoundEffectData)->value.name);
    text[strcspn(text, " ")] = 0;
    return 1;
}

static byte model_line_hit_text(ecs* world, entity graph, char* text, int size) {
    return model_line_sound_text(world, zox_get_link(world, graph, HitSoundLink), text, size);
}

static byte model_line_smash_text(ecs* world, entity graph, char* text, int size) {
    return zox_has(graph, BlockSmash) && model_line_sound_text(world, zox_get_link(world, graph, BreakSoundLink), text, size);
}

static byte model_line_tag_text(ecs* world, entity graph, char* text, int size) {
    const entity tag = zox_get_link(world, graph, BlockKindLink);
    return tag && snprintf(text, size, "%s", zox_get_name(tag)) > 0;
}

static byte model_line_decor_text(ecs* world, entity graph, char* text, int size) {
    return zox_has(graph, BlockDecor) && snprintf(text, size, "1") > 0;
}

static byte model_line_slot_text(ecs* world, entity graph, char* text, int size) {
    if (!zox_has(graph, SlotType)) {
        return 0;
    }
    model_line_slot_name(zox_getv(graph, SlotType), text, size);
    return 1;
}

#define model_line_shade { "voxel", &zox_id(PinA), tool_byte, NULL, node_line_needed | node_line_shade }
#define model_line_count(value) { "count", &zox_id(PinB), tool_byte, value }
// a box in a 32nd of the model, a round one's position its middle
#define model_line_box { "position", &zox_id(Shape3Position), tool_byte3, NULL, node_line_needed }, \
    { "size", &zox_id(Shape3Size), tool_byte3, NULL, node_line_needed }
#define model_line_switch(name, pin) { name, &zox_id(pin), tool_byte, "0", 0, model_switch_words }
#define model_line_byte(name, value) { name, &zox_id(PinA), tool_byte, value }

static const NodeLineInput model_line_draw[] = { model_line_shade, model_line_box };
static const NodeLineInput model_line_dots[] = { model_line_shade, model_line_count("5"), model_line_box,
    { "depth", &zox_id(NodeDepth), tool_byte } };
static const NodeLineInput model_line_stripes[] = { model_line_shade, model_line_count("2"), model_line_box };
static const NodeLineInput model_line_hollow[] = { model_line_byte("thickness", "1"), model_line_box };
static const NodeLineInput model_line_colors[] = { { "color", &zox_id(PinColor), tool_color, NULL, 0, NULL, model_line_color },
    { "count", &zox_id(PinCount), tool_byte, "1" }, model_line_switch("complement", PinA),
    { "low", &zox_id(PinB), tool_float3 }, { "high", &zox_id(PinC), tool_float3 } };
static const NodeLineInput model_line_size[] = { { "min", &zox_id(PinSize), tool_float3, NULL, node_line_needed },
    { "max", &zox_id(PinA), tool_float3, NULL, node_line_needed }, model_line_switch("same_xz", PinB), model_line_switch("same_xy", PinC) };
static const NodeLineInput model_line_mutate[] = { { "range", &zox_id(PinA), tool_float3, NULL, node_line_needed } };
static const NodeLineInput model_line_traces[] = { model_line_shade, model_line_count("8") };
static const NodeLineInput model_line_leds[] = { model_line_shade, { "spacing", &zox_id(PinB), tool_byte, "4" } };
static const NodeLineInput model_line_rune[] = { model_line_shade };
static const NodeLineInput model_line_end[] = { model_line_switch("cube", PinA) };
// a block's
static const NodeLineInput model_line_tint[] = { { "brightness", &zox_id(PinA), tool_float, "1" }, model_line_switch("complement", PinB),
    { "glow", &zox_id(PinC), tool_byte, "0" } };
static const NodeLineInput model_line_swatch[] = { { "color", &zox_id(PinColor), tool_color, NULL, node_line_needed, NULL, model_line_color },
    model_line_byte("glow", "0") };
static const NodeLineInput model_line_block_box[] = { model_line_shade, model_line_box, { "bulge", &zox_id(PinC), tool_byte }, { "lean", &zox_id(PinD), tool_byte },
    { "blocks", &zox_id(PinB), tool_byte, "1" } };
static const NodeLineInput model_line_surface[] = { model_line_shade, { "of", &zox_id(NodeSurface), tool_byte, NULL, node_line_needed, model_surface_words } };
static const NodeLineInput model_line_shades[] = { model_line_switch("sorted", PinA), model_line_switch("secondary", PinB),
    { "glow", &zox_id(PinC), tool_byte, "0" } };
static const NodeLineInput model_line_ramp[] = { model_line_byte("steps", "10") };
static const NodeLineInput model_line_voronoi[] = { model_line_byte("regions", "16") };
static const NodeLineInput model_line_pebbles[] = { model_line_byte("count", "3"), model_line_switch("secondary", PinB) };
static const NodeLineInput model_line_counted[] = { model_line_byte("count", "3") };
static const NodeLineInput model_line_cells[] = { { "grid", &zox_id(CellGrid), tool_byte3, NULL, node_line_needed } };
static const NodeLineInput model_line_decay[] = { model_line_byte("decay", "50") };
// a body's (flesh/com)
#define model_line_number(name, pin, value) { name, &zox_id(pin), tool_float, value }
#define model_line_bone { "on", &zox_id(PinBone), tool_byte, NULL, node_line_needed, model_body_words }
#define model_line_group { "group", &zox_id(PinGroup), tool_byte, NULL, 0, model_group_words }
static const NodeLineInput model_line_skeleton[] = { model_line_number("tall", PinTall, "0.94"), model_line_number("heads", PinHeads, "7"),
    model_line_number("legs", PinLegs, "0.52"), model_line_number("knee", PinKnee, "0.5"), model_line_number("ankle", PinAnkle, "0.3"),
    model_line_number("neck", PinNeck, "0.3"), model_line_number("shoulders", PinShoulders, "1.4"), model_line_number("slope", PinSlope, "0.15"), model_line_number("shoulders_back", PinShouldersBack, "0"),
    model_line_number("hips", PinHips, "0.7"), model_line_number("waist", PinWaist, "1"), model_line_number("arms", PinArms, "0.32"),
    model_line_number("elbow", PinElbow, "0.52"), model_line_number("hand", PinHand, "0.6"), model_line_number("foot", PinFoot, "0.9"),
    model_line_number("frame", PinFrame, "1"), model_line_number("arch", PinArch, "0.06"), model_line_number("arms_out", PinArmsOut, "20"),
    model_line_number("elbow_bend", PinElbowBend, "8"), model_line_number("stance", PinStance, "0.7"), model_line_number("toes_out", PinToesOut, "12"),
    model_line_number("muscle", PinMuscle, "0.5"), model_line_number("muscle_high", PinMuscleHigh, "0.5"), model_line_number("fat", PinFat, "0.3"), model_line_number("fat_low", PinFatLow, "0.5"), model_line_number("jaw", PinJaw, "0.5"),
    model_line_number("ease", PinEase, "0"), model_line_number("sway", PinSway, "1"), model_line_number("ribs", PinRibs, "0.8"),
    model_line_number("arm_frame", PinArmFrame, "1"), model_line_number("leg_frame", PinLegFrame, "1"), model_line_number("hips_tall", PinHipsTall, "0"),
    model_line_number("bust", PinBust, "0") };
static const NodeLineInput model_line_flesh[] = { model_line_bone, model_line_number("from", PinStart, "0"), model_line_number("to", PinFinish, "1"),
    { "width", &zox_id(PinWidth), tool_float, NULL, node_line_needed, NULL, model_line_width },
    { "depth", &zox_id(PinDepth), tool_float, NULL, 0, NULL, model_line_depth }, { "push", &zox_id(PinPush), tool_float, NULL, 0, NULL, model_line_push },
    { "aside", &zox_id(PinAside), tool_float, NULL, 0, NULL, model_line_aside }, model_line_number("blend", PinBlend, "0.1"), model_line_number("round", PinRound, "1"),
    model_line_number("square", PinSquare, "0"), model_line_number("muscle", PinMuscle, "0"), model_line_number("muscle_high", PinMuscleHigh, "0"), model_line_number("fat", PinFat, "0"),
    model_line_number("fat_low", PinFatLow, "0"), model_line_number("jaw", PinJaw, "0") };
static const NodeLineInput model_line_pad[] = { model_line_bone, model_line_number("at", PinStart, "0.5"), model_line_number("aside", PinAside, "0"),
    model_line_number("push", PinPush, "0"), model_line_number("wide", PinWidth, "0.3"), model_line_number("long", PinHeight, "0.4"),
    model_line_number("thick", PinAmount, "0"), model_line_number("hang", PinHang, "0"), model_line_number("firm", PinFirm, "0"), model_line_number("muscle", PinMuscle, "0"), model_line_number("muscle_high", PinMuscleHigh, "0"),
    model_line_number("fat", PinFat, "0"), model_line_number("fat_low", PinFatLow, "0"), model_line_number("bust", PinBust, "0"), model_line_group };
static const NodeLineInput model_line_strand[] = { model_line_bone, { "onto", &zox_id(PinOnto), tool_byte, NULL, 0, model_body_words },
    { "at", &zox_id(PinStart), tool_float, NULL, 0, NULL, model_line_at }, { "aside", &zox_id(PinAside), tool_float, NULL, 0, NULL, model_line_aside },
    { "push", &zox_id(PinPush), tool_float, NULL, 0, NULL, model_line_push }, { "bow", &zox_id(PinBow), tool_float, NULL, 0, NULL, model_line_bow },
    { "width", &zox_id(PinWidth), tool_float, NULL, node_line_needed, NULL, model_line_width }, model_line_number("flat", PinFlat, "1"),
    model_line_number("blend", PinBlend, "0.02"), { "beads", &zox_id(PinBeads), tool_byte, "0" }, { "hole", &zox_id(PinHole), tool_byte, "0" },
    { "jaw", &zox_id(PinJaw), tool_float, NULL, 0, NULL, model_line_jaw }, { "jaw_at", &zox_id(PinJawAt), tool_float, NULL, 0, NULL, model_line_jaw_at },
    { "jaw_push", &zox_id(PinJawPush), tool_float, NULL, 0, NULL, model_line_jaw_push }, model_line_number("jaw_width", PinJawWidth, "0"),
    { "hips_at", &zox_id(PinHipsAt), tool_float, NULL, 0, NULL, model_line_hips_at },
    { "ends", &zox_id(PinEnds), tool_float, "0.1", 0, NULL, model_line_ends },
    { "color", &zox_id(PinA), tool_byte, NULL, node_line_shade }, { "shade", &zox_id(PinB), tool_byte, NULL, node_line_shade },
    { "tendon", &zox_id(PinC), tool_byte, NULL, node_line_shade }, model_line_number("muscle", PinMuscle, "0"),
    model_line_number("muscle_high", PinMuscleHigh, "0"), model_line_group };
static const NodeLineInput model_line_smooth[] = { model_line_bone, model_line_number("at", PinStart, "0.5"), model_line_number("aside", PinAside, "0"),
    model_line_number("push", PinPush, "0"), model_line_number("wide", PinWidth, "0.3"), model_line_number("long", PinHeight, "0.4"),
    model_line_number("much", PinAmount, "1"), model_line_number("firm", PinFirm, "0") };
static const NodeLineInput model_line_stroke[] = { model_line_bone, { "onto", &zox_id(PinOnto), tool_byte, NULL, 0, model_body_words },
    { "at", &zox_id(PinStart), tool_float, NULL, 0, NULL, model_line_at }, { "aside", &zox_id(PinAside), tool_float, NULL, 0, NULL, model_line_aside },
    { "push", &zox_id(PinPush), tool_float, NULL, 0, NULL, model_line_push }, { "bow", &zox_id(PinBow), tool_float, NULL, 0, NULL, model_line_bow },
    { "width", &zox_id(PinWidth), tool_float, NULL, node_line_needed, NULL, model_line_width }, model_line_number("high", PinAmount, "0"),
    model_line_number("firm", PinFirm, "0"), { "jaw", &zox_id(PinJaw), tool_float, NULL, 0, NULL, model_line_jaw },
    { "jaw_at", &zox_id(PinJawAt), tool_float, NULL, 0, NULL, model_line_jaw_at }, { "jaw_push", &zox_id(PinJawPush), tool_float, NULL, 0, NULL, model_line_jaw_push },
    { "hips_at", &zox_id(PinHipsAt), tool_float, NULL, 0, NULL, model_line_hips_at }, model_line_number("muscle", PinMuscle, "0"),
    model_line_number("muscle_high", PinMuscleHigh, "0"), model_line_number("fat", PinFat, "0"), model_line_number("fat_low", PinFatLow, "0"),
    model_line_number("bust", PinBust, "0") };
static const NodeLineInput model_line_cover[] = { model_line_shade, { "shade", &zox_id(PinB), tool_byte, NULL, node_line_needed | node_line_shade },
    { "hem", &zox_id(PinC), tool_byte, NULL, node_line_shade }, model_line_bone, model_line_number("from", PinStart, "-9"),
    model_line_number("to", PinFinish, "9"), model_line_number("dip", PinDip, "0") };
static const NodeLineInput model_line_mark[] = { model_line_shade, model_line_bone, model_line_number("at", PinStart, "0.5"), model_line_number("aside", PinAside, "0"),
    model_line_number("width", PinWidth, "0.1"), model_line_number("height", PinHeight, "0.1"), model_line_number("curve", PinCurve, "0"),
    model_line_number("tilt", PinTilt, "0"), { "both", &zox_id(PinBoth), tool_byte, "1" } };
static const NodeLineInput model_line_feature[] = { model_line_bone, model_line_number("at", PinStart, "0"), model_line_number("aside", PinAside, "0"),
    model_line_number("push", PinPush, "0"), model_line_number("size", PinRadius, "1"), model_line_number("wide", PinWidth, "1"), model_line_number("high", PinHeight, "1"),
    model_line_number("tilt", PinTilt, "0"), model_line_number("lean", PinLean, "0") };
// the words of a texture's hair line, lengths in heads
static const NodeLineInput model_line_hair[] = { { "color", &zox_id(PinA), tool_byte, NULL, node_line_needed | node_line_shade },
    { "light", &zox_id(PinLight), tool_byte, NULL, node_line_needed | node_line_shade }, { "shade", &zox_id(PinShade), tool_byte, NULL, node_line_needed | node_line_shade },
    { "on", &zox_id(PinBone), tool_byte, "head", 0, model_body_words }, { "over", &zox_id(PinOver), tool_byte, "0" }, { "locks", &zox_id(PinCount), tool_byte, "5" },
    model_line_number("length", PinHang, "0.6"), model_line_number("width", PinWidth, "0.3"), model_line_number("radius", PinRadius, "0.1"),
    model_line_number("fan", PinFan, "120"), model_line_number("turn", PinTurn, "0"), model_line_number("high", PinHigh, "0.6"), model_line_number("lift", PinLift, "0"),
    model_line_number("curl", PinCurl, "10"), model_line_number("side", PinSide, "0"), model_line_number("part", PinPart, "0"), model_line_number("air", PinAir, "0"),
    model_line_number("sweep", PinSweep, "0"), model_line_number("vary", PinVary, "0"), { "seed", &zox_id(PinSeed), tool_byte, "0" } };
static const NodeLineInput model_line_skin[] = { model_line_shade, { "shade", &zox_id(PinB), tool_byte, NULL, node_line_needed | node_line_shade },
    model_line_number("soft", PinBlend, "0"), model_line_number("thick", PinAmount, "0"), model_line_number("even", PinEven, "1"), model_line_number("wrap", PinWrap, "0"), model_line_number("keep", PinKeep, "0"),
    model_line_number("crease", PinCrease, "0"), model_line_number("crease_wide", PinCreaseWide, "0.07"), model_line_number("face", PinFace, "1"), model_line_number("flat", PinFlat, "0"), { "fat", &zox_id(PinC), tool_byte, NULL, node_line_shade },
    { "fat_shade", &zox_id(PinD), tool_byte, NULL, node_line_shade } };
static const NodeLineInput model_line_tone[] = { { "of", &zox_id(PinA), tool_byte, NULL, node_line_needed | node_line_shade },
    model_line_number("light", PinLight, "0"), model_line_number("turn", PinTurn, "0"), model_line_number("more", PinAmount, "0") };

// a cloth's (wear/ins/node.c)
#define model_line_of { "of", &zox_id(PinWearPart), tool_byte, NULL, node_line_needed, wear_part_words }
static const NodeLineInput model_line_wear[] = { model_line_shade, model_line_number("chest", PinWearChest, "0"), model_line_number("hips", PinWearHips, "0"),
    model_line_number("arms", PinWearArms, "0"), model_line_number("legs", PinWearLegs, "0"), model_line_number("loose", PinWearLoose, "1"),
    model_line_number("fall", PinWearFall, "1"), model_line_number("stiff", PinWearStiff, "0.2"), model_line_number("folds", PinWearFolds, "1"), model_line_number("flare", PinWearFlare, "0"),
    { "shade", &zox_id(PinWearShade), tool_byte, "0", node_line_shade }, model_line_switch("joined", PinWearJoined),
    { "weave", &zox_id(PinWearWeave), tool_byte, "plain", 0, wear_weave_words }, { "thread", &zox_id(PinWearThread), tool_byte, "0", node_line_shade } };
static const NodeLineInput model_line_part[] = { model_line_shade, model_line_of, { "from", &zox_id(PinWearFrom), tool_float3, NULL, node_line_needed },
    { "to", &zox_id(PinWearTo), tool_float3, NULL, node_line_needed }, model_line_number("taper", PinWearTaper, "0"), model_line_switch("fill", PinWearFill) };
static const NodeLineInput model_line_edge[] = { model_line_shade, model_line_of, { "end", &zox_id(PinWearEnd), tool_byte, "low", 0, wear_end_words },
    model_line_number("tall", PinWearTall, "1"), model_line_switch("hold", PinWearHold),
    { "stitch", &zox_id(PinWearStitch), tool_byte, "0", node_line_shade } };
static const NodeLineInput model_line_hang[] = { { "pieces", &zox_id(PinWearPieces), tool_byte, "2" }, { "bones", &zox_id(PinWearBones), tool_byte, "3" } };

// what the model is for
static const NodeLineInput model_line_block[] = { { "fill", NULL, tool_color, NULL, node_line_needed, NULL, model_line_fill, model_line_fill_text },
    { "sound", NULL, tool_byte, "wood", 0, NULL, model_line_hit, model_line_hit_text }, { "smash", NULL, tool_byte, NULL, 0, NULL, model_line_smash, model_line_smash_text },
    { "health", &zox_id(BlockHealth), tool_float2 }, { "light", &zox_id(BlockLight), tool_byte }, { "tag", NULL, tool_byte, NULL, 0, NULL, model_line_tag, model_line_tag_text },
    { "decor", NULL, tool_byte, NULL, 0, NULL, model_line_decor, model_line_decor_text } };
static const NodeLineInput model_line_item[] = { { "fill", NULL, tool_color, NULL, 0, NULL, model_line_fill, model_line_fill_text },
    { "slot", NULL, tool_byte, NULL, 0, NULL, model_line_slot, model_line_slot_text } };

static entity model_line_node(ecs* world, entity kind) {
    const entity boxes[] = { zox_id(ModelFillNode), zox_id(ModelBoxNode), zox_id(ModelHollowNode), zox_id(ModelPaintNode),
        zox_id(ModelSprinkleNode), zox_id(ModelSpeckleNode), zox_id(ModelStripesNode) };
    for (byte i = 0; i < sizeof(boxes) / sizeof(*boxes); i++) {
        if (boxes[i] == kind) {
            return spawn_node_model_in(world, prefab_node_model, kind, byte3_zero, byte3_zero);
        }
    }
    return spawn_node_model(world, prefab_node_model, kind);
}

#define model_line_inputs(list) list, sizeof(list) / sizeof(*list)
#define model_line(kind, adds, list) { &zox_id(kind), { &zox_id(ModelGraph), model_line_inputs(list), adds } }
#define model_line_plain(kind, adds) { &zox_id(kind), { &zox_id(ModelGraph), .colours = adds } }
#define model_line_whole(kind) { &zox_id(kind), { &zox_id(ModelGraph), .colours = node_line_unknown, .whole = 1 } }
#define model_line_first(kind, name, list, last) { &zox_id(kind), { &zox_id(ModelGraph), model_line_inputs(list), .word = name, \
    .begin = spawn_model_graph_new, .node = model_line_node, .end = last } }

void set_model_lines(ecs* world) {
    const struct { entity* kind; NodeLine line; } kinds[] = {
        model_line_first(BlockGraph, "block", model_line_block, "end cube=1"),
        model_line_first(ItemGraph, "item", model_line_item, "end"),
        { &zox_id(ModelGraph), { &zox_id(ModelGraph), .word = "model", .begin = spawn_model_graph_new, .node = model_line_node, .end = "end" } },
        model_line(ModelTintNode, 1, model_line_tint), model_line(ModelSwatchNode, 1, model_line_swatch),
        model_line(ModelBlockBoxNode, 0, model_line_block_box), model_line(ModelSurfaceNode, surface_shades - 1, model_line_surface),
        model_line(ModelShadesNode, node_line_unknown, model_line_shades), model_line(ModelRampNode, node_line_unknown, model_line_ramp),
        model_line(ModelVoronoiNode, 0, model_line_voronoi), model_line(ModelPebblesNode, 2, model_line_pebbles),
        model_line(ModelRootsNode, 0, model_line_counted), model_line(ModelVeinsNode, 0, model_line_counted),
        model_line(ModelCellsNode, 0, model_line_cells), model_line(ModelDecayNode, 0, model_line_decay),
        model_line(ModelTossNode, 0, model_line_counted), model_line_plain(ModelNoiseNode, 0), model_line_plain(ModelErodeNode, 0),
        model_line_plain(ModelFieldNode, 0), model_line_plain(ModelLayerNode, 0), model_line_plain(ModelBorderNode, 0),
        model_line_plain(ModelTuftsNode, 0), model_line_plain(ModelStrataNode, 0), model_line_plain(ModelSunNode, 0),
        model_line_plain(ModelGrainNode, 0), model_line_plain(ModelOutlineNode, node_line_unknown), model_line_plain(ModelRubbleNode, 0),
        model_line_plain(ModelGrowthRingsNode, 0), model_line_plain(ModelBarkNode, node_line_unknown), model_line_plain(ModelFallNode, 0),
        model_line_plain(ModelDarkNode, 0), model_line_plain(ModelRingsNode, 0), model_line_plain(ModelBandNode, 0),
        model_line_plain(ModelHueNode, 0), model_line_plain(ModelStemsNode, 0),
        // an item's, any model's
        model_line(ModelColorsNode, node_line_counted, model_line_colors), model_line(ModelSizeNode, 0, model_line_size),
        model_line(ModelFillNode, 0, model_line_draw), model_line(ModelBoxNode, 0, model_line_draw), model_line(ModelPaintNode, 0, model_line_draw),
        model_line(ModelHollowNode, 0, model_line_hollow), model_line(ModelSprinkleNode, 0, model_line_dots),
        model_line(ModelSpeckleNode, 0, model_line_dots), model_line(ModelStripesNode, 0, model_line_stripes),
        model_line(ModelMutateNode, 0, model_line_mutate), model_line(ModelTracesNode, 0, model_line_traces),
        model_line(ModelLedsNode, 0, model_line_leds), model_line(ModelRuneNode, 0, model_line_rune), model_line(ModelEndNode, 0, model_line_end),
        model_line(ModelWearNode, 0, model_line_wear), model_line(ModelPartNode, 0, model_line_part), model_line(ModelEdgeNode, 0, model_line_edge), model_line(ModelHangNode, 0, model_line_hang),
        { &zox_id(ModelGraphNode), { &zox_id(ModelGraph), node_line_another_in, 1, .another = 1 } },
        // a body's
        model_line(ModelToneNode, 1, model_line_tone), model_line(ModelSkeletonNode, 0, model_line_skeleton), model_line(ModelFleshNode, 0, model_line_flesh), model_line(ModelPadNode, 0, model_line_pad), model_line(ModelStrandNode, 0, model_line_strand),
        model_line(ModelSmoothNode, 0, model_line_smooth),
        model_line(ModelStrokeNode, 0, model_line_stroke),
        model_line(ModelCoverNode, 0, model_line_cover), model_line(ModelMarkNode, 0, model_line_mark), model_line(ModelFeatureNode, 0, model_line_feature), model_line(ModelSkinNode, 0, model_line_skin), model_line(ModelHairNode, 0, model_line_hair),
        // their settings aren't a line's: a shape or a model of another entity, a struct
        model_line_whole(ModelShapeNode), model_line_whole(ModelFillShapeNode), model_line_whole(ModelWfcNode), model_line_whole(ModelWfc2Node),
        model_line_whole(ModelMotifNode), model_line_whole(ModelCreepersNode), model_line_whole(ModelBonesNode),
    };
    for (size_t i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        zox_set_ptr(*kinds[i].kind, NodeLine, kinds[i].line);
    }
}
