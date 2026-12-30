// A body's points and what's drawn on them (fun/curve.c). Numbers in pixels of the graph's own size, y up, facing right
//  - a joint is a place that goes through its key poses in a turn of its flow, on another if it says so (a head of a chest). Read at any
//    moment, so what hangs from it can be where it was a little before: nothing's kept from one frame to the next

static float texture_turn(ecs* world, entity e) {
    return zox_has(e, FlowTurn) ? zox_getv(e, FlowTurn) : 0;
}

#define texture_joints_deep 8       // one on another
#define texture_hair_locks 12

// where the joint that input names is at a moment of its flow (turn, any number: it goes round)
static float2 texture_joint_at(const StackRun* run, const StackInput* input, float turn, byte deep) {
    ecs* world = run->world;
    const byte place = input->variable;
    const int step = place && place <= run->count && run->values[place - 1].set ? run->values[place - 1].value.i : 0;
    // not a step: its line's left out and a frame's own value has its name (a tip, dbg/sheet.c)
    if (step < 1 || step > run->stack->count || deep == texture_joints_deep) {
        return float2_zero;
    }
    StackRun at = *run;
    at.step = &run->stack->steps[step - 1];
    StackInput inputs[node_step_inputs];
    if (zox_has(at.step->node, TextureKneeNode)) {      // between two, its halves as long as it says, bowed to a side
        const int ends = stack_inputs(&at, zox_id(PinPosition), inputs, node_step_inputs);
        if (ends < 2) {
            return float2_zero;
        }
        const float2 a = texture_joint_at(run, &inputs[0], turn, deep + 1), b = texture_joint_at(run, &inputs[1], turn, deep + 1);
        const float half = texture_input_float(&at, zox_id(PinWidth), 8) / 2, reach = float2_distance(a, b) / 2;
        const float out = half > reach && reach > 0 ? sqrtf(half * half - reach * reach) * texture_input_float(&at, zox_id(PinBend), 1) : 0;
        return (float2) { (a.x + b.x) / 2 - (b.y - a.y) / 2 / float_max(reach, 0.01f) * out, (a.y + b.y) / 2 + (b.x - a.x) / 2 / float_max(reach, 0.01f) * out };
    }
    float2 is = float2_zero;
    const int keys = stack_inputs(&at, zox_id(PinPosition), inputs, node_step_inputs);
    if (keys) {
        float t = turn * texture_input_float(&at, zox_id(PinB), 1) + texture_input_float(&at, zox_id(PinA), 0);
        t = (t - floorf(t)) * keys;
        const int key = int_min(keys - 1, t);
        const float2* from = stack_input_of(&at, &inputs[key], zox_id(Float2Value));
        const float2* to = stack_input_of(&at, &inputs[(key + 1) % keys], zox_id(Float2Value));
        const float part = zox_ease(zox_ease_in_out, t - key);
        is = from && to ? (float2) { from->x + (to->x - from->x) * part, from->y + (to->y - from->y) * part } : is;
    }
    const StackInput of = stack_input_find(&at, zox_id(PinOf));
    return of.source ? float2_add(is, texture_joint_at(run, &of, turn, deep + 1)) : is;
}

// curve goes on from its last point by length, count points more: turned by turn degrees from straight down (forward over 0), swinging
//  - each point later and further than the one before: by lag of a turn at its end, its root's own way followed as late
static void texture_curve_hang(const StackRun* run, entity e, const StackInput* root, TextureCurve* curve, float length, float turn, float tip,
    float wave, float later)
{
    const float swing = texture_input_float(run, zox_id(PinSwing), 0), lag = texture_input_float(run, zox_id(PinLag), 0.25f);
    const float times = texture_input_float(run, zox_id(PinB), 1), phase = texture_turn(run->world, e);
    const float width = curve->widths[curve->count - 1];
    const float2 now = root ? texture_joint_at(run, root, phase, 0) : float2_zero;
    const int from = curve->count - 1, count = texture_curve_points - curve->count;
    float2 at = curve->points[from];
    for (int i = 1; i <= count; i++) {
        const float s = (float) i / count, before = phase - lag * s - later;
        const float angle = (turn + swing * s * sinf(before * times * 2 * (float) M_PI) + wave * sinf(s * 4.5f + later * 20)) * degreesToRadians;
        at = float2_add(at, (float2) { sinf(angle) * length / count, -cosf(angle) * length / count });
        const float2 was = root ? texture_joint_at(run, root, before + later, 0) : float2_zero;
        curve->points[from + i] = (float2) { at.x + (was.x - now.x) * s, at.y + (was.y - now.y) * s };
        curve->widths[from + i] = i == count ? tip : float_max(2, width + (tip - width) * s * s);     // thin only at its tip
    }
    curve->count += count;
}

static void texture_curve_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    ecs* world = run->world;
    StackInput points[texture_curve_points], widths[texture_curve_points];
    const float phase = texture_turn(world, e), unit = texture_units(run, e) / size.x;
    TextureCurve curve = { .count = stack_inputs(run, zox_id(PinPosition), points, texture_curve_points - 2), .sharp = texture_input_float(run, zox_id(PinCorner), 0) };
    const int widths_count = stack_inputs(run, zox_id(PinWidth), widths, texture_curve_points);
    const float2* offset = stack_input(run, zox_id(PinOffset), zox_id(Float2Value));
    for (byte i = 0; i < curve.count; i++) {
        curve.points[i] = texture_joint_at(run, &points[i], phase, 0);
        if (offset) {
            curve.points[i] = float2_add(curve.points[i], *offset);
        }
        const float* width = widths_count ? stack_input_of(run, &widths[int_min(i, widths_count - 1)], zox_id(FloatValue)) : NULL;
        curve.widths[i] = width ? *width : 2;
    }
    if (!curve.count) {
        return;
    }
    const float length = texture_input_float(run, zox_id(PinHang), 0);
    if (length > 0) {
        texture_curve_hang(run, e, &points[curve.count - 1], &curve, length, texture_input_float(run, zox_id(PinTurn), 0),
            texture_input_float(run, zox_id(PinTip), 1), 0, 0);
        curve.cut = curve.widths[curve.count - 1] > 2.5f;
    }
    TextureShape shape = create_texture_shape(size);
    texture_shape_curve(&shape, size, unit, &curve);
    draw_texture_shape(data->value, size, &shape, texture_input_tone(run), texture_input_float(run, zox_id(PinShade), 0.35f),
        texture_input_byte(run, zox_id(PinInk), 0));
    dispose_texture_shape(&shape);
}

// a head's hair: its locks placed round it by the seed, each a curve that hangs (texture_curve_hang)
//  - behind it: from its crown to its nape, falling. Over it: its mass, from nape to brow, with a fringe over the face and a bright streak
//  - "side" is which way its head looks: 1 its picture's, -1 the other, between them it's seen from the front
static void texture_hair_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const StackInput head = stack_input_find(run, zox_id(PinPosition));
    const float phase = texture_turn(run->world, e), unit = texture_units(run, e) / size.x;
    const float2 at = texture_joint_at(run, &head, phase, 0);
    const uint seed = (uint) seed_of(texture_input_int(run, zox_id(PinSeed), 0), "hair", 0);    // both halves of one head's the same
    const byte over = texture_input_byte(run, zox_id(PinOver), 0), locks = int_min(texture_hair_locks, texture_input_byte(run, zox_id(PinCount), 5));
    const float radius = texture_input_float(run, zox_id(PinRadius), 5), length = texture_input_float(run, zox_id(PinHang), 8);
    const float spread = texture_input_float(run, zox_id(PinFan), 40), wave = texture_input_float(run, zox_id(PinCurl), 10);
    const float turn = texture_input_float(run, zox_id(PinTurn), 0), width = texture_input_float(run, zox_id(PinWidth), 4);
    const float shade = texture_input_float(run, zox_id(PinShade), 0.35f);
    const float side = texture_input_float(run, zox_id(PinSide), 1);
    const color c = texture_input_tone(run);
    TextureShape mass = create_texture_shape(size);
    if (over) {
        const TextureCurve cap = { { { at.x - side * radius * 0.75f, at.y - radius * 0.35f }, { at.x - side * radius * 0.65f, at.y + radius * 0.35f },
            { at.x - side * radius * 0.05f, at.y + radius * 0.7f }, { at.x + side * radius * 0.6f, at.y + radius * 0.5f } },
            { radius * 0.6f, radius * 1.05f, radius * 1.05f, radius * 0.6f }, 4, 0 };
        texture_shape_curve(&mass, size, unit, &cap);
    }
    TextureCurve curves[texture_hair_locks];
    for (byte i = 0; i < locks; i++) {
        const float part = locks > 1 ? (float) i / (locks - 1) : 0.5f, own = texture_random(seed, i, over), other = texture_random(seed, i, 2 + over);
        // over: from behind the ear to the brow, shorter to the front. Behind: down its back, the lowest first
        const float place = over ? 170 - 130 * part : 215 - 95 * part, out = over ? 0.55f : 0.7f;
        const float2 root = { at.x + side * cosf(place * degreesToRadians) * radius * out, at.y + sinf(place * degreesToRadians) * radius * out };
        const float way = side * (turn + (over ? spread * (part - 0.3f) : spread * (0.1f - part)) + 14 * (own - 0.5f));
        curves[i] = (TextureCurve) { { root }, { width * (0.85f + 0.4f * other) }, 1, 0 };
        texture_curve_hang(run, e, &head, &curves[i], length * (0.75f + 0.5f * own) * (over ? 1.3f - 0.95f * part : 1), way, 0.9f,
            wave * (other > 0.5f ? 1 : -1), 0.06f * part);
        texture_shape_curve(&mass, size, unit, &curves[i]);
    }
    // all of it as one, then each lock's own light and shadow on it
    draw_texture_shape(data->value, size, &mass, c, shade * 0.7f, texture_input_byte(run, zox_id(PinInk), 0));
    for (byte i = 0; i < locks; i++) {
        TextureShape shape = create_texture_shape(size);
        texture_shape_curve(&shape, size, unit, &curves[i]);
        draw_texture_shape(data->value, size, &shape, c, shade, 0);
        dispose_texture_shape(&shape);
    }
    // the streak: part of a ring round it, on what's lit
    const float shine = texture_input_float(run, zox_id(PinLight), 0) + 0.28f;
    for (int p = 0; p < size.x * size.y && over; p++) {
        const float2 from = { (p % size.x + 0.5f) * unit - at.x, (p / size.x + 0.5f) * unit - at.y };
        const float distance = sqrtf(from.x * from.x + from.y * from.y) / radius;
        if (mass.in[p] && color_equal(data->value[p], c) && distance > 0.72f && distance < 0.95f && from.y > radius * 0.35f && from.x * (side < 0 ? -1 : 1) > -radius * 0.6f) {
            data->value[p] = texture_tone(c, shine);
        }
    }
    dispose_texture_shape(&mass);
}

// a box on a joint, cel shaded as a curve is
static void texture_box_joint_step(const StackRun* run, entity e, TextureData* data, int2 size, const StackInput* joint) {
    const float unit = texture_units(run, e) / size.x;
    const float2 half = float2_multiply_float(texture_input_float2(run, zox_id(PinSize), float2_one), 0.5f);
    const float2 middle = float2_add(texture_joint_at(run, joint, texture_turn(run->world, e), 0), texture_input_float2(run, zox_id(PinOffset), float2_zero));
    TextureShape shape = create_texture_shape(size);
    // to a whole pixel, a small shape keeps its form as it moves
    const float2 corner = { roundf((middle.x - half.x) / unit) * unit, roundf((middle.y - half.y) / unit) * unit };
    texture_shape_box(&shape, size, unit, float2_add(corner, half), half, texture_input_float(run, zox_id(PinRound), 0));
    draw_texture_shape(data->value, size, &shape, texture_input_tone(run), texture_input_float(run, zox_id(PinShade), 0), texture_input_byte(run, zox_id(PinInk), 0));
    dispose_texture_shape(&shape);
}

// a clump of leaves on a joint
static void texture_leaves_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    const StackInput on = stack_input_find(run, zox_id(PinPosition));
    const float scale = size.x / texture_units(run, e);
    const float2 at = float2_add(texture_joint_at(run, &on, texture_turn(run->world, e), 0), texture_input_float2(run, zox_id(PinOffset), float2_zero));
    const float2 half = float2_multiply_float(texture_input_float2(run, zox_id(PinSize), (float2) { 16, 12 }), scale / 2);
    draw_texture_leaves(data->value, size, float2_multiply_float(at, scale), half, texture_input_byte(run, zox_id(PinCount), 60),
        texture_input_float(run, zox_id(PinWidth), 4) * scale, texture_input_tone(run), texture_input_float(run, zox_id(PinShade), 0.35f), texture_input_seed(run));
}
