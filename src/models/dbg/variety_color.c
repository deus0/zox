// What colours a build is, each by how much of it is seen: two palettes' distance, and how one is of its theme
#define variety_colors 48
typedef struct {
    float3 lab[variety_colors];
    float share[variety_colors];
    int count;
} VarietyPalette;

static inline float3 variety_lab(const float3 lch) {
    return (float3) { lch.x, lch.y * cosf(lch.z * degreesToRadians), lch.y * sinf(lch.z * degreesToRadians) };
}

// colours nearer than can be told apart are one
static void variety_palette_add(VarietyPalette* palette, color_rgb fill, float share) {
    const float3 lab = variety_lab(color_rgb_to_oklch(fill));
    int near = -1;
    for (int i = 0; i < palette->count; i++) {
        near = near < 0 || float3_distance(palette->lab[i], lab) < float3_distance(palette->lab[near], lab) ? i : near;
    }
    if (near < 0 || (palette->count < variety_colors && float3_distance(palette->lab[near], lab) > 0.02f)) {
        near = palette->count++;
        palette->lab[near] = lab;
    }
    palette->share[near] += share;
}

static void variety_palette_share(VarietyPalette* palette) {
    float all = 0;
    for (int i = 0; i < palette->count; i++) {
        all += palette->share[i];
    }
    for (int i = 0; i < palette->count; i++) {
        palette->share[i] /= all;
    }
}

static float variety_palette_from(const VarietyPalette* a, const VarietyPalette* b) {
    float sum = 0;
    for (int i = 0; i < a->count; i++) {
        float least = 1;
        for (int j = 0; j < b->count; j++) {
            least = fminf(least, float3_distance(a->lab[i], b->lab[j]));
        }
        sum += a->share[i] * least;
    }
    return sum;
}

// how far one's colours are from the nearest of the other's, both ways: 0.02 can just be seen
static float variety_palettes_apart(const VarietyPalette* a, const VarietyPalette* b) {
    return (variety_palette_from(a, b) + variety_palette_from(b, a)) * 0.5f;
}

// how far its colours are from any of its theme's, by their share
static float variety_palette_off(ecs* world, const VarietyPalette* palette, entity theme) {
    VarietyPalette all = { 0 };
    zox_each_child(world, theme, zox_id(ColorEntity), e) {
        if (all.count < variety_colors) {
            all.lab[all.count++] = variety_lab(zox_getv(e, ColorLCH));
        }
    }
    return variety_palette_from(palette, &all);
}

// its colours that aren't grey, in so many parts of the wheel
static int variety_palette_hues(const VarietyPalette* palette) {
    float parts[12] = { 0 };
    int count = 0;
    for (int i = 0; i < palette->count; i++) {
        const float3 lab = palette->lab[i];
        if (lab.y * lab.y + lab.z * lab.z > 0.04f * 0.04f) {
            parts[(int) (hue_wrap(atan2f(lab.z, lab.y) / degreesToRadians) / 30) % 12] += palette->share[i];
        }
    }
    for (int i = 0; i < 12; i++) {
        count += parts[i] > 0.005f;
    }
    return count;
}

// how far its dark and its light are from its middle, by their share
static float variety_palette_contrast(const VarietyPalette* palette) {
    float middle = 0, sum = 0;
    for (int i = 0; i < palette->count; i++) {
        middle += palette->lab[i].x * palette->share[i];
    }
    for (int i = 0; i < palette->count; i++) {
        sum += (palette->lab[i].x - middle) * (palette->lab[i].x - middle) * palette->share[i];
    }
    return sqrtf(sum);
}
