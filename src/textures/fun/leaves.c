// A clump of leaves: dark inside, small leaves over it that hang outward, those facing the light lighter, a hard step between
//  the tones. Middle and size in pixels, length a leaf's
static const float texture_leaf_tones[] = { -0.55f, 0, 0.7f };      // of its shade, the furthest from the light first

static void draw_texture_leaf(color* data, int2 size, float2 at, float2 way, float length, color c) {
    for (float t = 0; t < length; t += 0.5f) {
        const byte thick = t > length * 0.2f && t < length * 0.7f;
        for (byte side = 0; side <= thick; side++) {
            const int2 p = { (int) floorf(at.x + way.x * t - way.y * side), (int) floorf(at.y + way.y * t + way.x * side) };
            if (p.x >= 0 && p.x < size.x && p.y >= 0 && p.y < size.y) {
                data[p.y * size.x + p.x] = c;
            }
        }
    }
}

void draw_texture_leaves(color* data, int2 size, float2 middle, float2 half, int count, float length, color c, float shade, uint seed) {
    for (int i = 0; i < size.x * size.y; i++) {
        const float2 from = { (i % size.x + 0.5f - middle.x) / half.x, (i / size.x + 0.5f - middle.y) / half.y };
        if (from.x * from.x + from.y * from.y < 0.75f) {
            data[i] = texture_tone(c, -shade);
        }
    }
    for (byte tone = 0; tone < 3; tone++) {
        for (int i = 0; i < count; i++) {
            const float angle = texture_random(seed, i, 0) * 2 * (float) M_PI, out = sqrtf(texture_random(seed, i, 1)) * 0.92f;
            const float2 way = { cosf(angle) * out, sinf(angle) * out };
            const float light = way.x * texture_light.x + way.y * texture_light.y + (texture_random(seed, i, 2) - 0.5f) * 0.7f;
            if (tone != (light > 0.3f ? 2 : light > -0.25f)) {
                continue;
            }
            float2 hangs = { way.x + 0.25f * (texture_random(seed, i, 3) - 0.5f), way.y * 0.6f - 0.45f };
            const float is = float_max(0.01f, sqrtf(hangs.x * hangs.x + hangs.y * hangs.y));
            hangs = (float2) { hangs.x / is, hangs.y / is };
            draw_texture_leaf(data, size, (float2) { middle.x + way.x * half.x, middle.y + way.y * half.y }, hangs,
                length * (0.8f + 0.4f * texture_random(seed, i, 4)), texture_tone(c, texture_leaf_tones[tone] * shade));
        }
    }
}
