// parts of a picture, a character's or a thing's (sys/parts.c): a box with round corners, or a limb of two
//  halves. Places and sizes in pixels of its graph's own size, 32 if it has none, y up from its lower left, so a graph draws at any
#define texture_part_units 32.0f

typedef struct {
    float2 middle, half;    // a box's
    float round;            // its corners'
    float2 joints[3];       // a limb's: where it hangs from, its bend, its end
    float width;            // a limb's, 0 for a box
    float tip, toe;         // so much of its end is its tip (a hand, a shoe), reaching this far forward
} TexturePart;


static float texture_segment_distance(float2 p, float2 a, float2 b, float* along) {
    const float2 way = float2_sub(b, a), from = float2_sub(p, a);
    const float length = way.x * way.x + way.y * way.y;
    *along = length > 0 ? clampf((from.x * way.x + from.y * way.y) / length, 0, 1) : 0;
    return float2_distance(from, (float2) { way.x * *along, way.y * *along });
}

// how p is to part: 0 outside, 1 in it, 2 in its tip
static byte texture_part_at(const TexturePart* part, float2 p) {
    if (!part->width) {
        const float2 out = { float_max(0, float_abs(p.x - part->middle.x) - part->half.x + part->round),
            float_max(0, float_abs(p.y - part->middle.y) - part->half.y + part->round) };
        return part->round ? sqrtf(out.x * out.x + out.y * out.y) <= part->round : !out.x && !out.y;
    }
    const float2 end = part->joints[2];
    if (part->toe && p.y >= end.y - part->width / 2 && p.y < end.y - part->width / 2 + part->tip &&
        p.x >= end.x - part->width / 2 && p.x < end.x + part->width / 2 + part->toe) {
        return 2;
    }
    float upper, lower;
    const byte in_upper = texture_segment_distance(p, part->joints[0], part->joints[1], &upper) <= part->width / 2;
    const byte in_lower = texture_segment_distance(p, part->joints[1], end, &lower) <= part->width / 2;
    const float length = float2_distance(part->joints[1], end);
    return in_lower && !part->toe && part->tip && (1 - lower) * length < part->tip - part->width / 2 ? 2 : in_upper || in_lower;
}

// a limb hung from joint, size its width and length, turned forward (to the right) by turn degrees, its lower half back by bend
TexturePart create_texture_limb(float2 joint, float2 size, float turn, float bend, float tip, float toe) {
    TexturePart part = { .width = size.x, .tip = tip, .toe = toe, .joints = { joint } };
    const float turns[2] = { turn * degreesToRadians, (turn - bend) * degreesToRadians };
    const float half = (size.y - size.x / 2) / 2;
    for (byte i = 0; i < 2; i++) {
        part.joints[i + 1] = (float2) { part.joints[i].x + sinf(turns[i]) * half, part.joints[i].y - cosf(turns[i]) * half };
    }
    return part;
}

TexturePart create_texture_box(float2 position, float2 size, float round) {
    const float2 half = { size.x / 2, size.y / 2 };
    return (TexturePart) { .middle = float2_add(position, half), .half = half, .round = float_min(round, float_min(half.x, half.y)) };
}

// part in its colour, its top pixels lit and its lowest shaded by shade; its tip in tip_color
void draw_texture_part(color* data, int2 size, const TexturePart* part, color c, color tip_color, float shade, float units) {
    const float2 unit = { units / size.x, units / size.y };
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const float2 p = { (x + 0.5f) * unit.x, (y + 0.5f) * unit.y };
            const byte is = texture_part_at(part, p);
            if (is) {
                const byte under = !texture_part_at(part, (float2) { p.x, p.y - unit.y });
                const byte over = !under && !texture_part_at(part, (float2) { p.x, p.y + unit.y });
                data[y * size.x + x] = texture_tone(is == 2 ? tip_color : c, under ? -shade : over ? shade * 0.5f : 0);
            }
        }
    }
}

