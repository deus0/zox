// a model lit (picture.c): each voxel's light by how its skin faces round it, so a curve's light is a curve, and its faces' own, so its steps show
#define picture_coarse 128          // what shadows go through is this fine at most
#define picture_open_rays 48
#define picture_shadow_rays 6
#define picture_floor 320           // the floor's shadow, a side

typedef struct {
    const PictureVoxels* v;
    int cell;                       // voxels a side of a coarse cell
    int side;                       // coarse cells
    byte* solid;
    float3* normals;                // a voxel's, smooth
    float* open;                    // how much of the sky round it it sees
    float3* lights;                 // this frame's
    PictureSmooth smooth;           // no points: it's drawn as its voxels are
    float* closed;                  // how much of the sky the floor round it misses, which no turn changes
} PictureLight;

static inline float3 picture_turned(float3 a, float turn) {
    const float c = cosf(turn), s = sinf(turn);
    return (float3) { a.x * c + a.z * s, a.y, a.z * c - a.x * s };
}

static inline float3 picture_ray(int i, int count, float wide) {        // the i'th of count evenly in a cone round +y
    const float y = 1 - (i + 0.5f) / count * (1 - wide), out = sqrtf(1 - y * y), a = i * 2.3999632f;
    return (float3) { cosf(a) * out, y, sinf(a) * out };
}

static inline float3 picture_round(float3 way, float3 ray) {            // a ray round +y, round way instead
    const float3 side = float3_normalize(float3_cross(way, fabsf(way.y) < 0.9f ? (float3) { 0, 1, 0 } : (float3) { 1, 0, 0 }));
    const float3 other = float3_cross(way, side);
    return float3_add(float3_add(float3_scale(side, ray.x), float3_scale(other, ray.z)), float3_scale(way, ray.y));
}

// is there anything from p along way, in coarse cells, no further than reach
static byte picture_blocked(const PictureLight* l, float3 p, float3 way, float reach) {
    for (float t = 0; t < reach; t += 0.8f) {
        const float3 at = float3_add(p, float3_scale(way, t));
        if (at.y >= l->side || (at.y < 0 && way.y <= 0) || at.x < 0 || at.z < 0 || at.x >= l->side || at.z >= l->side) {
            if (at.y >= l->side || way.y <= 0) {
                return 0;
            }
            continue;
        }
        if (at.y >= 0 && l->solid[((int) at.x * l->side + (int) at.y) * l->side + (int) at.z]) {
            return 1;
        }
    }
    return 0;
}

static void picture_floor_soften(float* dark) {                         // rays are few, their edges would show
    float* row = malloc(picture_floor * sizeof(float));
    for (byte pass = 0; pass < 4; pass++) for (int i = 0; i < picture_floor; i++) {
        const int start = pass & 1 ? i : i * picture_floor, step = pass & 1 ? picture_floor : 1;
        for (int j = 0; j < picture_floor; j++) {
            row[j] = 0;
            for (int k = -3; k <= 3; k++) {
                row[j] += dark[start + int_max(0, int_min(picture_floor - 1, j + k)) * step] / 7;
            }
        }
        for (int j = 0; j < picture_floor; j++) {
            dark[start + j * step] = row[j];
        }
    }
    free(row);
}

// how much of rays, wide round way, are blocked at each place of the floor (twice its side), in the model's own way round
static void picture_floor_rays(const PictureLight* l, float3 way, int rays, float wide, float reach, float* dark) {
    for (int x = 0; x < picture_floor; x++) for (int z = 0; z < picture_floor; z++) {
        const float3 p = { ((x + 0.5f) / picture_floor * 2 - 0.5f) * l->side, 0.4f, ((z + 0.5f) / picture_floor * 2 - 0.5f) * l->side };
        int blocked = 0;
        for (int j = 0; j < rays; j++) {
            blocked += picture_blocked(l, p, picture_round(way, picture_ray(j, rays, wide)), l->side * reach);
        }
        dark[x * picture_floor + z] = (float) blocked / rays;
    }
    picture_floor_soften(dark);
}

// each normal with those round it: a slope of voxels a step at a time looks as one
typedef struct {
    int3 low, size;                 // what its voxels seen fill, a place past each side not needed
    int* at;                        // there, 1 + which voxel
    float3* normals;                // the softened ones
} PictureSoften;

static PictureSoften create_picture_soften(const PictureVoxels* v) {
    PictureSoften s = { .low = int3_single(v->side) };
    int3 high = int3_zero;
    for (int i = 0; i < v->count; i++) {
        const int3 p = v->places[i];
        s.low = (int3) { int_min(s.low.x, p.x), int_min(s.low.y, p.y), int_min(s.low.z, p.z) };
        high = (int3) { int_max(high.x, p.x), int_max(high.y, p.y), int_max(high.z, p.z) };
    }
    s.size = (int3) { high.x - s.low.x + 1, high.y - s.low.y + 1, high.z - s.low.z + 1 };
    s.at = calloc((size_t) s.size.x * s.size.y * s.size.z, sizeof(int));
    s.normals = malloc(int_max(1, v->count) * sizeof(float3));
    for (int i = 0; i < v->count; i++) {
        const int3 p = int3_sub(v->places[i], s.low);
        s.at[((size_t) p.x * s.size.y + p.y) * s.size.z + p.z] = i + 1;
    }
    return s;
}

static void dispose_picture_soften(PictureSoften* s) {
    free(s->at);
    free(s->normals);
    *s = (PictureSoften) { 0 };
}

static inline int picture_light_reach(const PictureVoxels* v) {
    return int_max(2, v->side / 52);
}

static void picture_normals_soften(const PictureLight* l, PictureSoften* s, int from, int to) {
    const int reach = int_max(2, picture_light_reach(l->v) * 2 / 3);
    for (int i = from; i < to; i++) {
        const int3 p = int3_sub(l->v->places[i], s->low);
        float3 soft = float3_zero;
        for (int x = int_max(0, p.x - reach); x <= int_min(s->size.x - 1, p.x + reach); x++) for (int y = int_max(0, p.y - reach); y <= int_min(s->size.y - 1, p.y + reach); y++) {
            for (int z = int_max(0, p.z - reach); z <= int_min(s->size.z - 1, p.z + reach); z++) {
                const int j = s->at[((size_t) x * s->size.y + y) * s->size.z + z];
                if (j && float3_dot(l->normals[j - 1], l->normals[i]) > 0.5f) {
                    soft = float3_add(soft, l->normals[j - 1]);
                }
            }
        }
        s->normals[i] = float3_normalize(soft);
    }
}

// how each of its voxels faces: away from what's solid round it
static void picture_normals(PictureLight* l, int from, int to) {
    const PictureVoxels* v = l->v;
    const int reach = picture_light_reach(v);
    for (int i = from; i < to; i++) {
        const int3 p = v->places[i];
        float3 out = float3_zero;
        for (int x = -reach; x <= reach; x++) for (int y = -reach; y <= reach; y++) for (int z = -reach; z <= reach; z++) {
            if (x * x + y * y + z * z <= reach * reach && !picture_voxel(v, p.x + x, p.y + y, p.z + z)) {
                out = float3_add(out, (float3) { x, y, z });
            }
        }
        l->normals[i] = float3_length(out) > 0.01f ? float3_normalize(out) : (float3) { 0, 1, 0 };
    }
}

// and how much of the sky it sees
static void picture_opens(PictureLight* l, int from, int to) {
    for (int i = from; i < to; i++) {
        const int3 p = l->v->places[i];
        const float3 at = float3_add(float3_scale((float3) { p.x + 0.5f, p.y + 0.5f, p.z + 0.5f }, 1.0f / l->cell), float3_scale(l->normals[i], 1.8f));
        int blocked = 0;
        for (int j = 0; j < picture_open_rays; j++) {
            blocked += picture_blocked(l, at, picture_round(l->normals[i], picture_ray(j, picture_open_rays, 0.15f)), l->side * 0.14f);
        }
        l->open[i] = 1 - (float) blocked / picture_open_rays;
    }
}

// its voxels' light to be worked out, in the order of the functions over: all at once, or a few voxels a frame (light_volume.c)
static PictureLight start_picture_light(const PictureVoxels* v) {
    PictureLight l = { .v = v, .cell = int_max(1, v->side / picture_coarse) };
    l.side = v->side / l.cell;
    l.solid = calloc((size_t) l.side * l.side * l.side, 1);
    l.normals = malloc(v->count * sizeof(float3));
    l.open = malloc(v->count * sizeof(float));
    for (int i = 0; i < v->count; i++) {
        const int3 p = v->places[i];
        l.solid[((p.x / l.cell) * l.side + p.y / l.cell) * l.side + p.z / l.cell] = 1;
    }
    return l;
}

// what no turn changes of its voxels' light: how each faces and how much sky it sees
static PictureLight create_picture_light_voxels(const PictureVoxels* v) {
    PictureLight l = start_picture_light(v);
    l.lights = malloc(v->count * sizeof(float3));
    picture_normals(&l, 0, v->count);
    PictureSoften s = create_picture_soften(v);
    picture_normals_soften(&l, &s, 0, v->count);
    memcpy(l.normals, s.normals, v->count * sizeof(float3));
    dispose_picture_soften(&s);
    picture_opens(&l, 0, v->count);
    return l;
}

static PictureLight create_picture_light(const PictureVoxels* v, byte smooth) {
    PictureLight l = create_picture_light_voxels(v);
    if (smooth) {
        l.smooth = create_picture_smooth(v, l.open);
    }
    l.closed = malloc(picture_floor * picture_floor * sizeof(float));
    picture_floor_rays(&l, (float3) { 0, 1, 0 }, 32, 0.2f, 0.2f, l.closed);
    return l;
}

static void dispose_picture_light(PictureLight* l) {
    free(l->solid);
    free(l->normals);
    free(l->open);
    free(l->lights);
    free(l->closed);
    dispose_picture_smooth(&l->smooth);
}

static const float3 picture_key = { 0.46f, 0.56f, 0.69f }, picture_fill = { -0.8f, 0.2f, 0.56f };

static inline float3 picture_lit_by(float3 normal, float3 key, float3 fill, float open, float shadow) {
    const float k = fmaxf(0, float3_dot(normal, key)) * (0.3f + 0.7f * shadow), f = fmaxf(0, 0.25f + 0.75f * float3_dot(normal, fill)), sky = (0.7f + 0.3f * normal.y) * (0.3f + 0.7f * open);
    return (float3) { 0.62f * k + 0.18f * f + 0.44f * sky, 0.59f * k + 0.19f * f + 0.45f * sky, 0.54f * k + 0.23f * f + 0.49f * sky };
}

// how much of the key light each voxel gets at a turn
static void picture_shadows(PictureLight* l, float3 key) {
    for (int i = 0; i < l->v->count; i++) {
        const int3 p = l->v->places[i];
        const float3 from = float3_add(float3_scale((float3) { p.x + 0.5f, p.y + 0.5f, p.z + 0.5f }, 1.0f / l->cell), float3_scale(l->normals[i], 2.2f));
        int lit = 0;
        const byte faces = float3_dot(l->normals[i], key) > -0.1f;
        for (int j = 0; j < picture_shadow_rays && faces; j++) {
            lit += !picture_blocked(l, from, picture_round(key, picture_ray(j, picture_shadow_rays, 0.985f)), l->side * 2);
        }
        l->lights[i].x = (float) lit / picture_shadow_rays;
    }
}

typedef struct {
    int2 size;
    float3 eye, forward, right, up;
    float zoom;                     // pixels a unit at a unit off
    float* far_off;                 // 1 / how far off a pixel is, 0 nothing there
    float3* light;                  // a pixel's colour
} PictureView;

static void picture_quad(PictureView* view, const float3* corners, float3 c) {
    float2 at[4];
    float close[4];
    float2 low = { 1e9f, 1e9f }, high = { -1e9f, -1e9f };
    for (int i = 0; i < 4; i++) {
        const float3 off = float3_sub(corners[i], view->eye);
        close[i] = 1 / float3_dot(off, view->forward);
        at[i] = (float2) { view->size.x * 0.5f + float3_dot(off, view->right) * view->zoom * close[i], view->size.y * 0.5f - float3_dot(off, view->up) * view->zoom * close[i] };
        low = (float2) { fminf(low.x, at[i].x), fminf(low.y, at[i].y) };
        high = (float2) { fmaxf(high.x, at[i].x), fmaxf(high.y, at[i].y) };
    }
    const float near_by = (close[0] + close[1] + close[2] + close[3]) * 0.25f;
    const float turn = (at[1].x - at[0].x) * (at[2].y - at[0].y) - (at[1].y - at[0].y) * (at[2].x - at[0].x) < 0 ? -1 : 1;
    for (int y = int_max(0, floorf(low.y)); y <= int_min(view->size.y - 1, floorf(high.y)); y++) {
        for (int x = int_max(0, floorf(low.x)); x <= int_min(view->size.x - 1, floorf(high.x)); x++) {
            byte in = 1;
            for (int i = 0; i < 4 && in; i++) {
                const float2 a = at[i], b = at[(i + 1) % 4];
                in = ((b.x - a.x) * (y + 0.5f - a.y) - (b.y - a.y) * (x + 0.5f - a.x)) * turn >= -0.02f;
            }
            const size_t p = (size_t) y * view->size.x + x;
            if (in && near_by > view->far_off[p]) {
                view->far_off[p] = near_by;
                view->light[p] = c;
            }
        }
    }
}

// a triangle, its light from corner to corner
static void picture_triangle(PictureView* view, const float3* corners, const float3* lights, color_rgb c) {
    float2 at[3], low = { 1e9f, 1e9f }, high = { -1e9f, -1e9f };
    float close[3];
    for (int i = 0; i < 3; i++) {
        const float3 off = float3_sub(corners[i], view->eye);
        close[i] = 1 / float3_dot(off, view->forward);
        at[i] = (float2) { view->size.x * 0.5f + float3_dot(off, view->right) * view->zoom * close[i], view->size.y * 0.5f - float3_dot(off, view->up) * view->zoom * close[i] };
        low = (float2) { fminf(low.x, at[i].x), fminf(low.y, at[i].y) };
        high = (float2) { fmaxf(high.x, at[i].x), fmaxf(high.y, at[i].y) };
    }
    const float whole = (at[1].x - at[0].x) * (at[2].y - at[0].y) - (at[1].y - at[0].y) * (at[2].x - at[0].x);
    for (int y = int_max(0, floorf(low.y)); y <= int_min(view->size.y - 1, floorf(high.y)) && fabsf(whole) > 1e-6f; y++) {
        for (int x = int_max(0, floorf(low.x)); x <= int_min(view->size.x - 1, floorf(high.x)); x++) {
            float part[3];
            for (int i = 0; i < 3; i++) {
                const float2 a = at[(i + 1) % 3], b = at[(i + 2) % 3];
                part[i] = ((b.x - a.x) * (y + 0.5f - a.y) - (b.y - a.y) * (x + 0.5f - a.x)) / whole;
            }
            const float near_by = part[0] * close[0] + part[1] * close[1] + part[2] * close[2];
            const size_t p = (size_t) y * view->size.x + x;
            if (fminf(part[0], fminf(part[1], part[2])) >= -0.001f && near_by > view->far_off[p]) {
                const float3 light = float3_add(float3_scale(lights[0], part[0]), float3_add(float3_scale(lights[1], part[1]), float3_scale(lights[2], part[2])));
                view->far_off[p] = near_by;
                view->light[p] = (float3) { c.r / 255.0f * light.x, c.g / 255.0f * light.y, c.b / 255.0f * light.z };
            }
        }
    }
}

// a face's corner as the game's mesh darkens it (meshing3/fun/ao27.c): by what's beside it, over the face
static inline float picture_corner_dark(const PictureVoxels* v, int3 over, float3 side, float3 other) {
    const byte a = picture_voxel(v, over.x + side.x, over.y + side.y, over.z + side.z) > 0;
    const byte b = picture_voxel(v, over.x + other.x, over.y + other.y, over.z + other.z) > 0;
    const byte c = picture_voxel(v, over.x + side.x + other.x, over.y + side.y + other.y, over.z + side.z + other.z) > 0;
    const byte solid = a && b ? 3 : a + b + c;
    return solid == 3 ? ao_corner_darkness : solid == 2 ? ao_edge_darkness : solid ? ao_small_darkness : ao_no_neighbors;
}

static void picture_faces(PictureView* view, const PictureLight* l, const ColorRGBs* colors, byte look, byte light_by, float turn) {
    const PictureVoxels* v = l->v;
    const float unit = 1.0f / v->side;
    const float3 key = picture_turned(picture_key, -turn), fill = picture_turned(picture_fill, -turn);
    const PictureSmooth* m = &l->smooth;
    float3* points = malloc(int_max(1, m->count) * sizeof(float3));     // turned, and its light
    float3* lights = malloc(int_max(1, m->count) * sizeof(float3));
    for (int i = 0; i < m->count; i++) {
        points[i] = picture_turned(float3_sub(float3_scale(m->at[i], unit), (float3) { 0.5f, 0, 0.5f }), turn);
        lights[i] = float3_zero;
    }
    for (int i = 0; i < v->count && m->count; i++) {
        for (byte j = 0; j < 24; j++) {
            if (m->faces[i * 24 + j]) {
                lights[m->faces[i * 24 + j] - 1].x += l->lights[i].x;
            }
        }
    }
    for (int i = 0; i < m->count; i++) {
        lights[i] = picture_lit_by(float3_length(m->out[i]) > 0.01f ? float3_normalize(m->out[i]) : (float3) { 0, 1, 0 }, key, fill, m->points[i].open, lights[i].x / m->points[i].voxels);
    }
    const int3* ways = picture_ways;
    for (int i = 0; i < v->count; i++) {
        const int3 p = v->places[i];
        const byte voxel = picture_voxel(v, p.x, p.y, p.z);
        color_rgb c = !voxel || voxel > colors->length ? (color_rgb) { 196, 194, 192 } : colors->value[voxel - 1];
        if (look == model_picture_grey) {       // a clay, a little darker where it wears something dark
            const byte g = 118 + (c.r * 3 + c.g * 6 + c.b) / 10 * 0.36f;
            c = (color_rgb) { g, g, g };
        }
        for (byte j = 0; j < 6; j++) {
            if (picture_voxel(v, p.x + ways[j].x, p.y + ways[j].y, p.z + ways[j].z)) {
                continue;
            }
            const float3 way = { ways[j].x, ways[j].y, ways[j].z }, side = { way.y, way.z, way.x }, other = { way.z, way.x, way.y };
            const float3 middle = { (p.x + 0.5f + way.x * 0.5f) * unit - 0.5f, (p.y + 0.5f + way.y * 0.5f) * unit, (p.z + 0.5f + way.z * 0.5f) * unit - 0.5f };
            const float3 at = picture_turned(middle, turn);
            if (!m->count && float3_dot(float3_sub(view->eye, at), picture_turned(way, turn)) <= 0) {
                continue;
            }
            if (m->count) {
                float3 round[4], lit[4];
                for (byte k = 0; k < 4; k++) {
                    const int point = m->faces[(i * 6 + j) * 4 + k] - 1;
                    round[k] = points[point];
                    lit[k] = lights[point];
                }
                picture_triangle(view, round, lit, c);
                picture_triangle(view, (float3[]) { round[0], round[2], round[3] }, (float3[]) { lit[0], lit[2], lit[3] }, c);
                continue;
            }
            float3 corners[4];
            for (byte k = 0; k < 4; k++) {
                const float a = (k == 0 || k == 3 ? -0.5f : 0.5f) * unit, b = (k < 2 ? -0.5f : 0.5f) * unit;
                corners[k] = picture_turned(float3_add(middle, float3_add(float3_scale(side, a), float3_scale(other, b))), turn);
            }
            const float3 normal = float3_normalize(float3_add(float3_scale(l->normals[i], 0.92f), float3_scale(way, 0.08f)));
            const float3 by = picture_lit_by(normal, key, fill, light_by == model_light_slopes ? 1 : l->open[i], light_by ? 1 : l->lights[i].x);
            if (light_by == model_light_game || light_by == model_light_slopes) {
                float3 lit[4];
                for (byte k = 0; k < 4; k++) {
                    const float dark = picture_corner_dark(v, int3_add(p, ways[j]), float3_scale(side, k == 0 || k == 3 ? -1 : 1), float3_scale(other, k < 2 ? -1 : 1));
                    lit[k] = light_by == model_light_game ? float3_single(dark) : float3_scale(by, dark);
                }
                picture_triangle(view, corners, lit, c);
                picture_triangle(view, (float3[]) { corners[0], corners[2], corners[3] }, (float3[]) { lit[0], lit[2], lit[3] }, c);
                continue;
            }
            picture_quad(view, corners, (float3) { c.r / 255.0f * by.x, c.g / 255.0f * by.y, c.b / 255.0f * by.z });
        }
    }
    free(points);
    free(lights);
}

// what's behind it: the backdrop's two colours, and where the floor is, its shadow
static float3 picture_behind(const ModelPicture* p, const PictureView* view, const float* dark, float turn, int x, int y) {
    float t = (y + 0.5f) / view->size.y;
    t = t * t * (3 - 2 * t);
    const float2 off = { (x + 0.5f) / view->size.y - 0.5f * view->size.x / view->size.y, (y + 0.5f) / view->size.y - 0.42f };
    const float glow = 0.07f * expf(-(off.x * off.x + off.y * off.y) * 6);
    float3 c = float3_add(float3_lerp(p->top, p->bottom, t), float3_single(glow));
    const float3 way = float3_add(view->forward, float3_add(float3_scale(view->right, (x + 0.5f - view->size.x * 0.5f) / view->zoom),
        float3_scale(view->up, (view->size.y * 0.5f - y - 0.5f) / view->zoom)));
    if (way.y < -0.0001f) {
        const float3 at = picture_turned(float3_add(view->eye, float3_scale(way, -view->eye.y / way.y)), -turn);
        const float fx = (at.x + 1) * 0.5f * picture_floor - 0.5f, fz = (at.z + 1) * 0.5f * picture_floor - 0.5f;
        const int ix = (int) floorf(fx), iz = (int) floorf(fz);
        if (ix >= 0 && iz >= 0 && ix < picture_floor - 1 && iz < picture_floor - 1) {
            const float* d = &dark[ix * picture_floor + iz];
            const float tx = fx - ix, tz = fz - iz;
            const float shade = (d[0] * (1 - tz) + d[1] * tz) * (1 - tx) + (d[picture_floor] * (1 - tz) + d[picture_floor + 1] * tz) * tx;
            const float edge = clampf((1 - sqrtf(at.x * at.x + at.z * at.z)) * 4, 0, 1);
            c = float3_scale(c, 1 - shade * edge);
        }
    }
    // as high as it is at the model's middle
    const float high = view->eye.y + (view->size.y * 0.5f - y - 0.5f) / view->zoom * float3_length(float3_sub(view->eye, (float3) { 0, p->look_at.x, 0 }));
    if (p->lines > 0 && high > -0.5f * p->lines && fabsf(high - p->lines * roundf(high / p->lines)) * view->size.y < 1 * p->look_at.y) {
        c = float3_lerp(c, float3_single(0.55f), 0.55f);
    }
    return c;
}

// one view of it, turned by degrees, as rgb; there: how far off each pixel of it is, 0 where it isn't, NULL not asked
static void picture_lit_draw(const ModelPicture* p, PictureLight* l, const ColorRGBs* colors, float degrees, byte* rgb, float* there) {
    const float turn = degrees * degreesToRadians, down = p->look_at.z * degreesToRadians;
    const float distance = p->look_at.y * 0.5f / tanf(model_picture_fov * 0.5f * degreesToRadians);
    PictureView view = { .size = p->size, .forward = { 0, -sinf(down), -cosf(down) }, .right = { 1, 0, 0 }, .up = { 0, cosf(down), -sinf(down) } };
    view.eye = float3_sub((float3) { 0, p->look_at.x, 0 }, float3_scale(view.forward, distance));
    view.zoom = p->size.y * 0.5f / tanf(model_picture_fov * 0.5f * degreesToRadians);
    const size_t pixels = (size_t) p->size.x * p->size.y;
    view.far_off = calloc(pixels, sizeof(float));
    view.light = malloc(pixels * sizeof(float3));
    float* dark = malloc(picture_floor * picture_floor * sizeof(float));
    const float3 key = picture_turned(picture_key, -turn);
    picture_shadows(l, key);
    picture_floor_rays(l, key, 16, 0.97f, 2, dark);
    for (int i = 0; i < picture_floor * picture_floor; i++) {
        dark[i] = 0.42f * dark[i] + 0.5f * l->closed[i];
    }
    picture_faces(&view, l, colors, p->look, p->light, turn);
    for (int y = 0; y < p->size.y; y++) for (int x = 0; x < p->size.x; x++) {
        const size_t i = (size_t) y * p->size.x + x;
        if (there) {
            there[i] = view.far_off[i] > 0 ? 1 / view.far_off[i] : 0;
        }
        const float3 c = view.far_off[i] ? view.light[i] : picture_behind(p, &view, dark, turn, x, y);
        const float grain = motif_unit(motif_hash(7, x, y, 3));      // no bands in the backdrop
        rgb[i * 3] = (byte) clampf(c.x * 255 + grain, 0, 255);
        rgb[i * 3 + 1] = (byte) clampf(c.y * 255 + grain, 0, 255);
        rgb[i * 3 + 2] = (byte) clampf(c.z * 255 + grain, 0, 255);
    }
    free(dark);
    free(view.far_off);
    free(view.light);
}

static void picture_lit(ecs* world, const ModelPicture* p, const PictureVoxels* v, const char* name) {
    const ColorRGBs* colors = zox_get(p->model, ColorRGBs);
    PictureLight light = create_picture_light(v, p->smooth);
    const size_t bytes = (size_t) p->size.x * p->size.y * 3;
    byte* rgb = malloc(bytes);
    char path[1200];
    for (byte i = 0; i < p->angles_count; i++) {
        picture_lit_draw(p, &light, colors, p->angles[i], rgb, NULL);
        snprintf(path, sizeof(path), "%s/%02i_%s_%03i.png", p->out, p->index, name, (int) p->angles[i]);
        zox_save_png(path, rgb, p->size.x, p->size.y);
    }
    FILE* frames = p->turn && p->frames[0] ? fopen(p->frames, "wb") : NULL;
    for (int i = p->first; frames && i <= p->last; i++) {
        picture_lit_draw(p, &light, colors, i * 360.0f / p->turn, rgb, NULL);
        if (fwrite(rgb, 1, bytes, frames) != bytes) {
            zox_loge("[picture] frame %i couldn't be written", i);
            break;
        }
    }
    if (frames) {
        fclose(frames);
    }
    free(rgb);
    dispose_picture_light(&light);
}
