// a ground's picture (a tile's), each meets itself at its sides (sys/parts.c draws them for their nodes). y up from its lower left
#define texture_open_left 1
#define texture_open_right 2
#define texture_open_bottom 4
#define texture_open_top 8
#define texture_open_corners 16

typedef struct {
    color c;
    float cover, soft, amount;
} TextureCloud;

typedef struct {
    color c;
    float length, width, turn, fan, amount;     // pixels, degrees up from across and how far either side of that
} TextureScratch;

static float texture_random(uint seed, int x, int y) {
    return (position_seed2(seed, (int2) { x, y }) & 0xFFFF) / 65535.0f;
}

static int texture_wrap(int x, int size) {
    return ((x % size) + size) % size;
}

// stones, count across and up, gaps between them width pixels in c; each its own shade by vary, its top lit
void draw_texture_cells(color* data, int2 size, int count, float width, color c, float vary, uint seed) {
    count = int_max(1, int_min(count, size.x));
    byte* cells = malloc(size.x * size.y * 2);
    byte* gaps = cells + size.x * size.y;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const float2 p = { (x + 0.5f) * count / size.x, (y + 0.5f) * count / size.y };
            float first = 1e9f, second = 1e9f;
            int nearest = 0;
            for (int cy = (int) p.y - 2; cy <= (int) p.y + 2; cy++) {
                for (int cx = (int) p.x - 2; cx <= (int) p.x + 2; cx++) {
                    const int2 cell = { texture_wrap(cx, count), texture_wrap(cy, count) };
                    const float2 at = { cx + 0.15f + 0.7f * texture_random(seed, cell.x, cell.y), cy + 0.15f + 0.7f * texture_random(seed + 1, cell.x, cell.y) };
                    const float d = float2_distance(p, at);
                    if (d < first) {
                        second = first;
                        first = d;
                        nearest = cell.y * count + cell.x;
                    } else {
                        second = float_min(second, d);
                    }
                }
            }
            cells[y * size.x + x] = (byte) nearest;
            gaps[y * size.x + x] = (second - first) * size.x / count < width;
        }
    }
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const int i = y * size.x + x;
            const byte over = gaps[texture_wrap(y + 1, size.y) * size.x + x], under = gaps[texture_wrap(y - 1, size.y) * size.x + x];
            const float shade = (texture_random(seed + 2, cells[i], 0) - 0.5f) * 2 * vary;
            data[i] = gaps[i] ? c : texture_tone(data[i], shade + (over ? 0.16f : under ? -0.12f : 0));
        }
    }
    free(cells);
}

// count bits of c, up to most pixels wide, their tops lit
void draw_texture_specks(color* data, int2 size, int count, int most, color c, uint seed) {
    for (int i = 0; i < count; i++) {
        const int2 at = { texture_random(seed, i, 0) * size.x, texture_random(seed, i, 1) * size.y };
        const int width = 1 + (int) (texture_random(seed, i, 2) * most), height = 1 + (int) (texture_random(seed, i, 3) * (width + 1) / 2);
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (width > 2 && height > 1 && y == height - 1 && (x == 0 || x == width - 1)) {
                    continue;   // its upper corners off
                }
                data[texture_wrap(at.y + y, size.y) * size.x + texture_wrap(at.x + x, size.x)] = texture_tone(c, height > 1 && y == height - 1 ? 0.15f : 0);
            }
        }
    }
}

// to by t over c, c's alpha kept
static color texture_blend(color c, color to, float t) {
    return (color) { c.r + (to.r - c.r) * t, c.g + (to.g - c.g) * t, c.b + (to.b - c.b) * t, c.a };
}

// smooth noise, 0 to 1, that meets itself after cells of it
static float texture_smooth(float2 p, int2 cells, uint seed) {
    const int2 at = { (int) floorf(p.x), (int) floorf(p.y) };
    const float u = p.x - at.x, v = p.y - at.y, x = u * u * (3 - 2 * u), y = v * v * (3 - 2 * v);
    const int left = texture_wrap(at.x, cells.x), right = texture_wrap(at.x + 1, cells.x), low = texture_wrap(at.y, cells.y), high = texture_wrap(at.y + 1, cells.y);
    const float under = texture_random(seed, left, low) * (1 - x) + texture_random(seed, right, low) * x;
    const float over = texture_random(seed, left, high) * (1 - x) + texture_random(seed, right, high) * x;
    return under * (1 - y) + over * y;
}

// patches of cloud's colour, cells of them across and up, each finer within the last. cover: the share of it that has any. soft: how slowly one begins, 0 at once
void draw_texture_clouds(color* data, int2 size, int2 cells, const TextureCloud* cloud, uint seed) {
    const float soft = float_max(0.01f, cloud->soft);
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            float sum = 0, whole = 0, weight = 1;
            for (int fine = 1; fine <= 8; fine *= 2) {
                const int2 finer = { cells.x * fine, cells.y * fine };
                sum += weight * texture_smooth((float2) { (x + 0.5f) * finer.x / size.x, (y + 0.5f) * finer.y / size.y }, finer, seed + fine);
                whole += weight;
                weight *= 0.5f;
            }
            // a sum of many keeps to its middle: spread out again
            const float is = clampf((sum / whole - 0.5f) * 1.8f + 0.5f, 0, 1);
            const float t = clampf((is - (1 - cloud->cover)) / soft, 0, 1) * cloud->amount;
            data[y * size.x + x] = texture_blend(data[y * size.x + x], cloud->c, t);
        }
    }
}

// count thin lines of scratch's colour, each its own length, way and strength, gone at its ends
void draw_texture_scratches(color* data, int2 size, int count, const TextureScratch* scratch, uint seed) {
    for (int i = 0; i < count; i++) {
        const float2 from = { texture_random(seed, i, 0) * size.x, texture_random(seed, i, 1) * size.y };
        const float length = float_max(1, scratch->length * (0.35f + 0.65f * texture_random(seed, i, 2)));
        const float way = (scratch->turn + scratch->fan * 2 * (texture_random(seed, i, 3) - 0.5f)) * degreesToRadians;
        const float amount = scratch->amount * (0.4f + 0.6f * texture_random(seed, i, 4)), half = scratch->width / 2;
        const float2 along = { cosf(way), sinf(way) };
        const int2 low = { (int) floorf(float_min(from.x, from.x + along.x * length) - half - 1), (int) floorf(float_min(from.y, from.y + along.y * length) - half - 1) };
        const int2 high = { (int) ceilf(float_max(from.x, from.x + along.x * length) + half + 1), (int) ceilf(float_max(from.y, from.y + along.y * length) + half + 1) };
        for (int y = low.y; y <= high.y; y++) {
            for (int x = low.x; x <= high.x; x++) {
                const float2 to = { x + 0.5f - from.x, y + 0.5f - from.y };
                const float on = to.x * along.x + to.y * along.y, off = fabsf(to.y * along.x - to.x * along.y);
                const float ends = clampf(4 * float_min(on, length - on) / length, 0, 1), t = clampf(half + 0.5f - off, 0, 1) * ends * amount;
                color* c = &data[texture_wrap(y, size.y) * size.x + texture_wrap(x, size.x)];
                *c = t > 0 ? texture_blend(*c, scratch->c, t) : *c;
            }
        }
    }
}

// soft bands across, count of them up it, amount lighter and darker
void draw_texture_ripples(color* data, int2 size, int count, float amount, uint seed) {
    const float tau = 2 * (float) M_PI, a = texture_random(seed, 0, 0), b = texture_random(seed, 1, 0);
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const float u = (x + 0.5f) / size.x, v = (y + 0.5f) / size.y;
            const float wave = sinf(tau * (v * count + a + 0.18f * sinf(tau * (u + b)) + 0.1f * sinf(tau * (2 * u + a))));
            data[y * size.x + x] = texture_tone(data[y * size.x + x], amount * (wave > 0.6f ? 1 : wave < -0.5f ? -0.8f : 0));
        }
    }
}

// how deep a side's band is at i along it, ragged by up to that much more: the same at both its ends
static float texture_band(int i, int length, float depth, float ragged, uint seed) {
    const float rough = texture_random(seed, i, 0), slow = 0.5f + 0.5f * sinf(2 * (float) M_PI * (i * 2.0f / length + texture_random(seed, -1, 0)));
    return depth + ragged * (0.65f * rough + 0.35f * slow);
}

// how far within the band of each side of its tile a pixel is, under 0 past it (left, right, bottom, top)
static void texture_bands(float in[4], int2 at, int2 size, int2 tile, float depth, float ragged, uint seed) {
    const int2 p = { at.x % tile.x, at.y % tile.y };
    const float to[4] = { p.x, tile.x - 1 - p.x, p.y, tile.y - 1 - p.y };
    for (byte i = 0; i < 4; i++) {
        in[i] = texture_band(i < 2 ? at.y : at.x, i < 2 ? size.y : size.x, depth, ragged, seed + i) - to[i];
    }
}

// c along the sides of each tile that are open (texture_open_*) of those asked for, depth pixels deep, its lower rim shaded
//  - an inside corner's (its two sides closed, the tile past the corner open) where the bands of the tiles beside it meet
//  - c of no alpha cuts it away
void draw_texture_edge(color* data, int2 size, int2 tile, byte open, byte sides, float depth, float ragged, color c, float shade, uint seed) {
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            float in[4], most = 0;
            texture_bands(in, (int2) { x, y }, size, tile, depth, ragged, seed);
            for (byte i = 0; i < 4; i++) {
                most = open & sides & (1 << i) ? float_max(most, in[i]) : most;
            }
            if (open & texture_open_corners) {
                for (byte i = 0; i < 4; i++) {
                    const byte across = i & 1, up = 2 + (i >> 1);
                    most = (sides & (1 << across)) && (sides & (1 << up)) ? float_max(most, float_min(in[across], in[up])) : most;
                }
            }
            if (most > 0) {
                const float light = texture_random(seed + 9, x, y / 3);
                data[y * size.x + x] = c.a ? texture_tone(c, most <= 1 ? -shade : (light - 0.5f) * shade) : c;
            }
        }
    }
}

// all but the bands along sides cut away: what's left lies over the tiles beside
void draw_texture_spill(color* data, int2 size, int2 tile, byte sides, float depth, float ragged, uint seed) {
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            float in[4];
            byte kept = 0;
            texture_bands(in, (int2) { x, y }, size, tile, depth, ragged, seed);
            for (byte i = 0; i < 4; i++) {
                kept |= (sides & (1 << i)) && in[i] > 0;
            }
            if (!kept) {
                data[y * size.x + x] = color_clear;
            }
        }
    }
}

// where two open sides of a tile meet its corner is cut round, by round pixels
void draw_texture_corners(color* data, int2 size, int2 tile, byte open, float round) {
    for (int i = 0; i < size.x * size.y; i++) {
        const int x = i % size.x % tile.x, y = i / size.x % tile.y;
        const byte right = x >= tile.x / 2, top = y >= tile.y / 2;
        const byte sides = (right ? texture_open_right : texture_open_left) | (top ? texture_open_top : texture_open_bottom);
        const float2 in = { round - (right ? tile.x - 1 - x : x) - 0.5f, round - (top ? tile.y - 1 - y : y) - 0.5f };
        if ((open & sides) == sides && in.x > 0 && in.y > 0 && in.x * in.x + in.y * in.y > round * round) {
            data[i] = color_clear;
        }
    }
}
