// A build as it's drawn, its triangles in the world, seen from a few sides with no gpu: what of it is filled, how near that is and its colour
#define variety_views 4
#define variety_mask 96                 // pixels a side of what's measured
static const struct { const char* name; float turn, down; } variety_sides[variety_views] = { { "front", 0, 0 }, { "side", 90, 0 }, { "corner", 35, 25 }, { "top", 0, 90 } };

typedef struct {
    float3 at[3];
    color_rgb fill;
    byte glow;
} VarietyTriangle;

typedef struct {
    VarietyTriangle* all;
    int count, held;
    float3 low, high;
    byte broken;                        // a point of it is no number
} VarietyShape;

// how it's laid in a view: from where, and how large a metre is along each of the world's ways
typedef struct {
    float3 middle, scale;
} VarietyFit;

typedef struct {
    float near;                         // 0 nothing's there
    float3 normal;
    int triangle;
} VarietyPixel;

static color_rgb variety_color(ecs* world, entity section, const int* corners) {
    const MeshColors* colors = zox_get(section, MeshColors);
    float3 sum = float3_zero;
    for (int i = 0; i < 3; i++) {
        const color c = colors->value[corners[i]];
        sum = float3_add(sum, (float3) { c.r, c.g, c.b });
    }
    // a textured one's own colours are only its light: half of it, or with soft normals all of it and in red alone (builder_vertex_color)
    const byte textured = zox_has(section, FillColor) && zox_valid(zox_get_link(world, section, TextureLink));
    const color fill = textured ? zox_getv(section, FillColor) : color_white;
    if (textured && sum.y + sum.z == 0) {
        sum = float3_single(sum.x * 0.5f);
    }
    sum = textured ? (float3) { fill.r * sum.x / 382.5f, fill.g * sum.y / 382.5f, fill.b * sum.z / 382.5f } : float3_scale(sum, 1 / 3.0f);
    return (color_rgb) { fminf(255, sum.x), fminf(255, sum.y), fminf(255, sum.z) };
}

static void variety_shape_section(ecs* world, VarietyShape* shape, entity section, const builder_place* at) {
    const MeshVertices* vertices = zox_get(section, MeshVertices);
    const MeshIndicies* indices = zox_get(section, MeshIndicies);
    const MeshColors* colors = zox_get(section, MeshColors);
    for (int i = 0; i + 2 < indices->length; i += 3) {
        if (shape->count == shape->held) {
            shape->held = int_max(4096, shape->held * 2);
            shape->all = realloc(shape->all, shape->held * sizeof(VarietyTriangle));
        }
        VarietyTriangle* to = &shape->all[shape->count++];
        for (int j = 0; j < 3; j++) {
            to->at[j] = builder_place_point(at, vertices->value[indices->value[i + j]]);
            shape->broken |= !isfinite(to->at[j].x + to->at[j].y + to->at[j].z);
            shape->low = shape->count == 1 && !j ? to->at[j] : float3_min(shape->low, to->at[j]);
            shape->high = shape->count == 1 && !j ? to->at[j] : float3_max(shape->high, to->at[j]);
        }
        to->fill = variety_color(world, section, &indices->value[i]);
        to->glow = colors->value[indices->value[i]].a;
    }
}

// all that's drawn under e, a build or a piece of one
static void variety_shape_add(ecs* world, VarietyShape* shape, entity e, const builder_place* at) {
    zox_each_child(world, e, zox_id(BuilderSection), section) {
        variety_shape_section(world, shape, section, at);
    }
    zox_each_child(world, e, zox_id(BuilderPiece), piece) {
        const builder_place in = { zox_getv(piece, LocalPosition3D), zox_getv(piece, LocalRotation3D), zox_getv(piece, LocalScale3) }, place = builder_place_in(at, &in);
        variety_shape_add(world, shape, piece, &place);
    }
}

static inline float variety_diagonal(const VarietyShape* shape) {
    return shape->count ? float3_distance(shape->low, shape->high) : 0;
}

static float variety_area(const VarietyShape* shape) {
    float area = 0;
    for (int i = 0; i < shape->count; i++) {
        const float3* at = shape->all[i].at;
        area += float3_length(float3_cross(float3_sub(at[1], at[0]), float3_sub(at[2], at[0]))) * 0.5f;
    }
    return area;
}

// the same for the same triangles and colours
static uint variety_hash(const VarietyShape* shape) {
    uint hash = 2166136261u;
    for (int i = 0; i < shape->count; i++) {
        const VarietyTriangle* t = &shape->all[i];
        const byte* bytes = (const byte*) t->at;
        for (size_t j = 0; j < sizeof(t->at); j++) {
            hash = (hash ^ bytes[j]) * 16777619u;
        }
        hash = (hash ^ t->fill.r ^ ((uint) t->fill.g << 8) ^ ((uint) t->fill.b << 16) ^ ((uint) t->glow << 24)) * 16777619u;
    }
    return hash;
}

// a view's right and up, and the way to who looks
static void variety_ways(int view, float3* right, float3* up, float3* to_eye) {
    const float turn = variety_sides[view].turn * degreesToRadians, down = variety_sides[view].down * degreesToRadians;
    *right = (float3) { cosf(turn), 0, -sinf(turn) };
    *up = (float3) { -sinf(turn) * sinf(down), cosf(down), -cosf(turn) * sinf(down) };
    *to_eye = (float3) { sinf(turn) * cosf(down), sinf(down), cosf(turn) * cosf(down) };
}

// pixels, side x side of them, nearest first. A fit's scale is pixels a metre
static void variety_draw(const VarietyShape* shape, int view, const VarietyFit* fit, int side, VarietyPixel* pixels) {
    float3 right, up, to_eye;
    variety_ways(view, &right, &up, &to_eye);
    memset(pixels, 0, (size_t) side * side * sizeof(VarietyPixel));
    for (int i = 0; i < shape->count; i++) {
        float3 p[3], seen[3];
        for (int j = 0; j < 3; j++) {
            p[j] = float3_multiply(float3_sub(shape->all[i].at[j], fit->middle), fit->scale);
            seen[j] = (float3) { float3_dot(p[j], right) + side * 0.5f, side * 0.5f - float3_dot(p[j], up), float3_dot(p[j], to_eye) };
        }
        const float2 a = { seen[1].x - seen[0].x, seen[1].y - seen[0].y }, b = { seen[2].x - seen[0].x, seen[2].y - seen[0].y };
        const float whole = a.x * b.y - a.y * b.x;
        if (fabsf(whole) < 1e-6f) {
            continue;
        }
        const float3 normal = float3_normalize(float3_cross(float3_sub(p[1], p[0]), float3_sub(p[2], p[0])));
        const int x0 = int_max(0, floorf(fminf(seen[0].x, fminf(seen[1].x, seen[2].x)))), x1 = int_min(side - 1, ceilf(fmaxf(seen[0].x, fmaxf(seen[1].x, seen[2].x))));
        const int y0 = int_max(0, floorf(fminf(seen[0].y, fminf(seen[1].y, seen[2].y)))), y1 = int_min(side - 1, ceilf(fmaxf(seen[0].y, fmaxf(seen[1].y, seen[2].y))));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            const float2 c = { x + 0.5f - seen[0].x, y + 0.5f - seen[0].y };
            const float v = (c.x * b.y - c.y * b.x) / whole, w = (a.x * c.y - a.y * c.x) / whole;
            if (v < 0 || w < 0 || v + w > 1) {
                continue;
            }
            const float near = side * 4 + seen[0].z + (seen[1].z - seen[0].z) * v + (seen[2].z - seen[0].z) * w;
            VarietyPixel* to = &pixels[y * side + x];
            if (near > to->near) {
                *to = (VarietyPixel) { near, normal, i };
            }
        }
    }
}

// one's pixels from a side, as what's measured: 1 where it's filled
typedef struct {
    byte filled[variety_mask * variety_mask];
    float near[variety_mask * variety_mask];
    float3 normal[variety_mask * variety_mask];
} VarietyMask;

static void variety_masked(const VarietyShape* shape, int view, const VarietyFit* fit, VarietyPixel* pixels, VarietyMask* mask) {
    variety_draw(shape, view, fit, variety_mask, pixels);
    for (int i = 0; i < variety_mask * variety_mask; i++) {
        mask->filled[i] = pixels[i].near > 0;
        mask->near[i] = pixels[i].near;
        mask->normal[i] = pixels[i].normal;
    }
}

// where two are both filled, how much of that is another surface: nearer or further by a fiftieth of the view, or turned another way
static float variety_relief(const VarietyMask* a, const VarietyMask* b) {
    int both = 0, other = 0;
    for (int i = 0; i < variety_mask * variety_mask; i++) {
        if (a->filled[i] && b->filled[i]) {
            both++;
            other += fabsf(a->near[i] - b->near[i]) > variety_mask * 0.02f || float3_dot(a->normal[i], b->normal[i]) < 0.9f;
        }
    }
    return both ? (float) other / both : 0;
}
