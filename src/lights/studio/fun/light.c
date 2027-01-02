// how each voxel of a model faces, by what's round it, so a curve's light is a curve, and how much of the sky it sees: for the game's
//  light boxes (sys/light_volume.c) and the picture tool (models/dbg/picture_lit.c)
#define picture_coarse 128          // what shadows go through is this fine at most
#define picture_open_rays 48
#define picture_soft_most 0.5f      // how alike those round a voxel face, to turn it their way

#define picture_sheet 0.5f            // under so much of a flat wall's pull outwards and
#define picture_sheet_solid 0.6f      //  of what's solid round it there, a voxel is a sheet's: as much air on both its sides
#define picture_sheet_steep_solid 0.8f    // of what's solid round a steep sheet, a voxel thick, and
#define picture_sheet_aside 0.8f       //  of a flat wall's pull along it, a lock's corner more
#define picture_sheet_wide 0.2f        // and its narrower way spreads so much of how far is looked, squared, past a lock three voxels thick (a round sheet 0.25)
#define picture_sheet_steps 24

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
byte picture_blocked(const VoxelsLight* l, float3 p, float3 way, float reach) {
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
// each normal with those round it: a slope of voxels a step at a time looks as one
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

static void picture_normals_soften(const VoxelsLight* l, PictureSoften* s, int from, int to) {
    const int reach = int_max(2, picture_light_reach(l->v) * 2 / 3);
    for (int i = from; i < to; i++) {
        const int3 p = int3_sub(l->v->places[i], s->low);
        float3 soft = float3_zero, all = float3_zero;
        int count = 0;
        for (int x = int_max(0, p.x - reach); x <= int_min(s->size.x - 1, p.x + reach); x++) for (int y = int_max(0, p.y - reach); y <= int_min(s->size.y - 1, p.y + reach); y++) {
            for (int z = int_max(0, p.z - reach); z <= int_min(s->size.z - 1, p.z + reach); z++) {
                const int j = s->at[((size_t) x * s->size.y + y) * s->size.z + z];
                if (!j) {
                    continue;
                }
                all = float3_add(all, l->normals[j - 1]);
                count++;
                if (float3_dot(l->normals[j - 1], l->normals[i]) > 0.5f) {
                    soft = float3_add(soft, l->normals[j - 1]);
                }
            }
        }
        // one that faces away from most of those round it is wrong, a dot on cloth close to skin
        const byte alone = float3_dot(all, l->normals[i]) < 0 && float3_length(all) > count * picture_soft_most;
        s->normals[i] = float3_normalize(alone ? all : soft);
    }
}

static inline byte picture_near(const PictureNear* n, int x, int y, int z) {
    return n->at[((x + n->reach) * n->wide + y + n->reach) * n->wide + z + n->reach];
}

// air between solid and solid along an axis taken as solid, for what may be cloth (air on both its sides along one): a skirt just off the hips is their
//  outside, no wall of its own
static void picture_near_fill(PictureNear* n) {
    enum { filled = 2 };
    const int w = n->wide, steps[3] = { w * w, w, 1 };
    for (int axis = 0; axis < 3; axis++) {
        const int step = steps[axis], across = steps[(axis + 1) % 3], other = steps[(axis + 2) % 3];
        for (int i = 0; i < w; i++) for (int j = 0; j < w; j++) {
            byte* line = n->at + i * across + j * other;
            int first = 0, last = w - 1;
            while (first < w && line[first * step] != 1) {
                first++;
            }
            while (last > first && line[last * step] != 1) {
                last--;
            }
            for (int k = first + 1; k < last; k++) {
                line[k * step] = line[k * step] ? line[k * step] : filled;
            }
        }
    }
}

static void picture_near_read(const PictureVoxels* v, int3 p, PictureNear* n) {
    const int r = n->reach;
    byte* at = n->at;
    for (int x = -r; x <= r; x++) for (int y = -r; y <= r; y++) for (int z = -r; z <= r; z++) {
        *at++ = picture_voxel(v, p.x + x, p.y + y, p.z + z) != 0;
    }
    if ((!picture_near(n, 1, 0, 0) && !picture_near(n, -1, 0, 0)) || (!picture_near(n, 0, 1, 0) && !picture_near(n, 0, -1, 0)) ||
        (!picture_near(n, 0, 0, 1) && !picture_near(n, 0, 0, -1))) {
        picture_near_fill(n);
    }
}

// is a voxel in a sheet, and the way across it, out from the middle of it all
//  - what's solid round it spreads two ways in a sheet, along its length alone in a lock of hair
//  - from the way out, again and again less of what runs along the solid, till only what's across is left
static byte picture_sheet_normal(const VoxelsLight* l, int3 p, const PictureNear* n, float3* normal) {
    const int reach = n->reach;
    float xx = 0, yy = 0, zz = 0, xy = 0, xz = 0, yz = 0;
    int solid = 0;
    for (int x = -reach; x <= reach; x++) for (int y = -reach; y <= reach; y++) for (int z = -reach; z <= reach; z++) {
        if (x * x + y * y + z * z <= reach * reach && picture_near(n, x, y, z)) {
            xx += x * x, yy += y * y, zz += z * z, xy += x * y, xz += x * z, yz += y * z;
            solid++;
        }
    }
    const float all = xx + yy + zz + 0.01f;
    float3 along = { 0.5f, 0.6f, 0.7f }, way = float3_normalize(float3_add(float3_sub(int3_to_float3(p), l->middle), (float3) { 0.01f, 0.02f, 0.03f }));
    float longest = 0, thick = 0;
    for (int i = 0; i < picture_sheet_steps; i++) {
        const float3 a = { along.x * xx + along.y * xy + along.z * xz, along.y * yy + along.x * xy + along.z * yz, along.z * zz + along.x * xz + along.y * yz };
        const float3 w = { way.x * xx + way.y * xy + way.z * xz, way.y * yy + way.x * xy + way.z * yz, way.z * zz + way.x * xz + way.y * yz };
        longest = float3_length(a);
        thick = float3_dot(w, way);
        along = float3_normalize(float3_add(a, float3_scale(along, 0.01f)));
        way = float3_normalize(float3_sub(float3_scale(way, all), w));
    }
    *normal = way;
    return all - longest - thick > solid * (reach * reach - 3) * picture_sheet_wide;
}

// is a voxel in a steep sheet: air on both its sides, two voxels along way and back, and what pulls it pulls along way (a lock's corner is pulled aside)
static inline byte picture_sheet_steep(const PictureNear* n, float3 way, float3 out, float aside) {
    const int3 by = { roundf(way.x * 2), roundf(way.y * 2), roundf(way.z * 2) };
    return !picture_near(n, by.x, by.y, by.z) && !picture_near(n, -by.x, -by.y, -by.z) &&
        float3_length(float3_sub(out, float3_scale(way, float3_dot(out, way)))) < aside;
}

// how each of its voxels faces: away from what's solid round it
static void picture_normals(VoxelsLight* l, int from, int to) {
    const PictureVoxels* v = l->v;
    const int reach = picture_light_reach(v);
    PictureNear beside = { .reach = int_max(3, reach) };
    beside.wide = beside.reach * 2 + 1;
    beside.at = malloc(beside.wide * beside.wide * beside.wide);
    float flat = 0, half = 0;           // a flat wall's: how far out it pulls, what's solid
    for (int x = 0; x <= reach; x++) for (int y = -reach; y <= reach; y++) for (int z = -reach; z <= reach; z++) {
        const byte within = x * x + y * y + z * z <= reach * reach;
        flat += within * x;
        half += within;
    }
    for (int i = from; i < to; i++) {
        const int3 p = v->places[i];
        picture_near_read(v, p, &beside);
        float3 out = float3_zero;
        int solid = 0;
        for (int x = -reach; x <= reach; x++) for (int y = -reach; y <= reach; y++) for (int z = -reach; z <= reach; z++) {
            if (x * x + y * y + z * z > reach * reach) {
                continue;
            }
            if (picture_near(&beside, x, y, z)) {
                solid++;
            } else {
                out = float3_add(out, (float3) { x, y, z });
            }
        }
        // the steps of a slope pull a sheet a voxel thick to one side or the other, and fill more round it
        const byte thin = float3_length(out) < flat * picture_sheet && solid < half * picture_sheet_solid;
        float3 across;
        if (solid < half * picture_sheet_steep_solid && picture_sheet_normal(l, p, &beside, &across) &&
            (thin || picture_sheet_steep(&beside, across, out, flat * picture_sheet_aside))) {
            l->normals[i] = across;
        } else {
            l->normals[i] = float3_length(out) > 0.01f ? float3_normalize(out) : (float3) { 0, 1, 0 };
        }
    }
    free(beside.at);
}

// and how much of the sky it sees
static void picture_opens(VoxelsLight* l, int from, int to) {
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

// its voxels' light to be worked out, in the order of the functions over: all at once, or a few voxels a frame (sys/light_volume.c)
static VoxelsLight start_voxels_light(const PictureVoxels* v) {
    VoxelsLight l = { .v = v, .cell = int_max(1, v->side / picture_coarse) };
    l.side = v->side / l.cell;
    l.solid = calloc((size_t) l.side * l.side * l.side, 1);
    l.normals = malloc(v->count * sizeof(float3));
    l.open = malloc(v->count * sizeof(float));
    for (int i = 0; i < v->count; i++) {
        const int3 p = v->places[i];
        l.solid[((p.x / l.cell) * l.side + p.y / l.cell) * l.side + p.z / l.cell] = 1;
        l.middle = float3_add(l.middle, float3_scale(int3_to_float3(p), 1.0f / v->count));
    }
    return l;
}

// what no turn changes of its voxels' light: how each faces and how much sky it sees
VoxelsLight create_voxels_light(const PictureVoxels* v) {
    VoxelsLight l = start_voxels_light(v);
    picture_normals(&l, 0, v->count);
    PictureSoften s = create_picture_soften(v);
    picture_normals_soften(&l, &s, 0, v->count);
    memcpy(l.normals, s.normals, v->count * sizeof(float3));
    dispose_picture_soften(&s);
    picture_opens(&l, 0, v->count);
    return l;
}

void dispose_voxels_light(VoxelsLight* l) {
    free(l->solid);
    free(l->normals);
    free(l->open);
}
