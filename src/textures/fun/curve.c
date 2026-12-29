// Shapes of a picture that bend (sys/curve.c): a line through points, soft or sharp at them, as wide as it's told at each. An arm, a
//  torso, a lock of hair, a scarf's end are all one. Worked out in fractions of a pixel, then a pixel's in it by its middle
//  - cel shaded: its colour flat, and a cooler darker tone where it faces away from the light, a hard edge between
#define texture_curve_points 6
#define texture_curve_parts 6       // straight parts between two points

typedef struct {
    float2 points[texture_curve_points];
    float widths[texture_curve_points];
    byte count;
    float sharp;                    // how much of a corner it has at its points, 0 to 1
    byte cut;                       // its end straight across, a hem: else round
} TextureCurve;

// what's in a shape, and how far each pixel is to its side: 0 on its middle line, 1 at its edge, by the way to it
typedef struct {
    float2* away;
    byte* in;
} TextureShape;

static const float2 texture_light = { 0.5f, 0.86f };    // from above and before, everything faces right

static TextureShape create_texture_shape(int2 size) {
    const int count = size.x * size.y;
    return (TextureShape) { malloc(count * sizeof(float2)), calloc(count, 1) };
}

static void dispose_texture_shape(TextureShape* shape) {
    free(shape->away);
    free(shape->in);
}

static float2 texture_curve_at(const TextureCurve* curve, int i, float t) {
    const float2* p = curve->points;
    const int last = curve->count - 1;
    const float2 a = p[i], b = p[i + 1];
    const float2 before = p[int_max(0, i - 1)], after = p[int_min(last, i + 2)];
    const float soft = 0.5f * (1 - curve->sharp), t2 = t * t, t3 = t2 * t;
    const float from = 2 * t3 - 3 * t2 + 1, to = 3 * t2 - 2 * t3, out = t3 - 2 * t2 + t, in = t3 - t2;
    const float straight = curve->sharp;    // a corner goes straight at the next point
    const float2 m = { (b.x - before.x) * soft + (b.x - a.x) * straight, (b.y - before.y) * soft + (b.y - a.y) * straight };
    const float2 n = { (after.x - a.x) * soft + (b.x - a.x) * straight, (after.y - a.y) * soft + (b.y - a.y) * straight };
    return (float2) { a.x * from + b.x * to + m.x * out + n.x * in, a.y * from + b.y * to + m.y * out + n.y * in };
}

// the pixels of curve added to shape, a pixel unit of its numbers wide
static void texture_shape_curve(TextureShape* shape, int2 size, float unit, const TextureCurve* curve) {
    const float2 end = curve->points[curve->count - 1], last = curve->count > 1 ? texture_curve_at(curve, curve->count - 2, 0.7f) : end;
    const float2 on = float2_sub(end, last);
    for (int i = 0; i + 1 < curve->count; i++) {
        for (int part = 0; part < texture_curve_parts; part++) {
            const float t0 = (float) part / texture_curve_parts, t1 = (float) (part + 1) / texture_curve_parts;
            const float2 a = texture_curve_at(curve, i, t0), b = texture_curve_at(curve, i, t1);
            const float2 way = float2_sub(b, a);
            const float length = way.x * way.x + way.y * way.y;
            const float wide = float_max(curve->widths[i], curve->widths[i + 1]) / 2 + unit;
            const int2 from = { int_max(0, (float_min(a.x, b.x) - wide) / unit), int_max(0, (float_min(a.y, b.y) - wide) / unit) };
            const int2 to = { int_min(size.x - 1, (float_max(a.x, b.x) + wide) / unit), int_min(size.y - 1, (float_max(a.y, b.y) + wide) / unit) };
            for (int y = from.y; y <= to.y; y++) {
                for (int x = from.x; x <= to.x; x++) {
                    const float2 middle = { (x + 0.5f) * unit, (y + 0.5f) * unit }, p = float2_sub(middle, a);
                    if (curve->cut && (middle.x - end.x) * on.x + (middle.y - end.y) * on.y > 0) {
                        continue;
                    }
                    const float along = length > 0 ? clampf((p.x * way.x + p.y * way.y) / length, 0, 1) : 0;
                    const float2 off = { p.x - way.x * along, p.y - way.y * along };
                    const float t = t0 + (t1 - t0) * along, half = ((1 - t) * curve->widths[i] + t * curve->widths[i + 1]) / 2;
                    const float distance = sqrtf(off.x * off.x + off.y * off.y);
                    const int at = y * size.x + x;
                    if (half > 0 && distance <= half) {
                        const float2 away = { off.x / half, off.y / half }, was = shape->away[at];
                        if (!shape->in[at] || away.x * away.x + away.y * away.y < was.x * was.x + was.y * was.y) {
                            shape->away[at] = away;
                        }
                        shape->in[at] = 1;
                    }
                }
            }
        }
    }
}

static void texture_shape_box(TextureShape* shape, int2 size, float unit, float2 middle, float2 half, float round) {
    const TexturePart part = create_texture_box(float2_sub(middle, half), (float2) { half.x * 2, half.y * 2 }, round);
    for (int i = 0; i < size.x * size.y; i++) {
        const float2 p = { (i % size.x + 0.5f) * unit, (i / size.x + 0.5f) * unit };
        if (texture_part_at(&part, p)) {
            shape->in[i] = 1;
            shape->away[i] = (float2) { (p.x - middle.x) / half.x, (p.y - middle.y) / half.y };
        }
    }
}

// a shadow's tone: darker and cooler, never towards black
static color texture_cool(color c, float amount) {
    return (color) { (byte) (c.r * (1 - 0.95f * amount)), (byte) (c.g * (1 - amount)), (byte) (c.b * (1 - 0.6f * amount)), c.a };
}

static byte texture_shape_has(const TextureShape* shape, int2 size, int x, int y) {
    return x >= 0 && y >= 0 && x < size.x && y < size.y && shape->in[y * size.x + x];
}

// shape in c, so much of it (shade, 0 to 1) in its shadow's tone
//  - ink: what's behind it is darkened a pixel round it, in its own colour, so an arm reads on a body
//  - no lone pixel: not of the shape's (one that's all it is stays: an eye's light), nor of a tone in it
static void draw_texture_shape(color* data, int2 size, TextureShape* shape, color c, float shade, byte ink) {
    const int count = size.x * size.y;
    byte* dark = calloc(count, 1);
    int pixels = 0;
    for (int i = 0; i < count; i++) {
        pixels += shape->in[i];
    }
    for (int i = 0; i < count; i++) {
        const int x = i % size.x, y = i / size.x;
        if (pixels > 1 && shape->in[i] && !texture_shape_has(shape, size, x - 1, y) && !texture_shape_has(shape, size, x + 1, y) &&
            !texture_shape_has(shape, size, x, y - 1) && !texture_shape_has(shape, size, x, y + 1)) {
            shape->in[i] = 0;
        }
        const float2 away = shape->away[i];
        dark[i] = shape->in[i] && away.x * texture_light.x + away.y * texture_light.y < shade * 2 - 1;
    }
    for (int i = 0; i < count; i++) {
        const int x = i % size.x, y = i / size.x;
        const int beside[4] = { i - 1, i + 1, i - size.x, i + size.x };
        const byte has[4] = { texture_shape_has(shape, size, x - 1, y), texture_shape_has(shape, size, x + 1, y),
            texture_shape_has(shape, size, x, y - 1), texture_shape_has(shape, size, x, y + 1) };
        byte same = 0, others = 0;
        for (byte j = 0; j < 4; j++) {
            same += has[j] && dark[beside[j]] == dark[i];
            others += has[j] && dark[beside[j]] != dark[i];
        }
        if (shape->in[i]) {
            data[i] = (!same && others ? !dark[i] : dark[i]) ? texture_cool(c, 0.4f) : c;
        } else if (ink && data[i].a && (has[0] || has[1] || has[2] || has[3])) {
            data[i] = texture_cool(data[i], 0.55f);
        }
    }
    free(dark);
}
