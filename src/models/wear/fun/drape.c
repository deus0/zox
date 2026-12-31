// A sheet of cloth let fall on a body: points, links between them that keep their length, and a push out of what's in the way. Nothing
//  of a wear node's in it, so that what hangs loose can be stepped with it too, once a frame (doc/plans/clothes_fit.md, step 4)
//  - the same sheet over the same body ends the same: steps of one size, points and links in the order they're in
typedef struct {
    float3 at, was;             // now, and a step ago
    byte held;                  // by a collar, a waistband: it stays where it is
} drape_point;

typedef struct {
    int a, b;
    float length;
    float pull, push;           // how much of a stretch and of a squeeze is put right in a round, 0 to 1 (cloth folds: little push)
} drape_link;

// how far each cell of a box is from what's in the way, from its cells' middles (0 in it)
typedef struct {
    float* apart;
    int3 from, size;
} drape_field;

typedef struct {
    drape_point* points;
    drape_link* links;
    int points_count, links_count;
} drape_sheet;

// how far p is from it, and the way that gets further
static float drape_apart(const drape_field* f, float3 p, float3* way) {
    p = float3_sub(p, int3_to_float3(f->from));
    const int x = int_clamp((int) floorf(p.x), 0, f->size.x - 2), y = int_clamp((int) floorf(p.y), 0, f->size.y - 2);
    const int z = int_clamp((int) floorf(p.z), 0, f->size.z - 2);
    const float tx = clampf(p.x - x, 0, 1), ty = clampf(p.y - y, 0, 1), tz = clampf(p.z - z, 0, 1);
    const float* a = &f->apart[(x * f->size.y + y) * f->size.z + z];
    const float* b = a + f->size.y * f->size.z;
    const int up = f->size.z;
    const float a0 = float_lerp(a[0], a[1], tz), a1 = float_lerp(a[up], a[up + 1], tz);
    const float b0 = float_lerp(b[0], b[1], tz), b1 = float_lerp(b[up], b[up + 1], tz);
    const float a2 = float_lerp(a0, a1, ty), b2 = float_lerp(b0, b1, ty);
    way->x = b2 - a2;
    way->y = float_lerp(a1 - a0, b1 - b0, tx);
    way->z = float_lerp(float_lerp(a[1] - a[0], a[up + 1] - a[up], ty), float_lerp(b[1] - b[0], b[up + 1] - b[up], ty), tx);
    return float_lerp(a2, b2, tx);
}

// out to off from what's in the way, the way it gets further
static float3 drape_out(const drape_field* f, float3 p, float off) {
    float3 way;
    const float apart = drape_apart(f, p, &way);
    if (apart >= off) {
        return p;
    }
    const float length = float3_length(way);
    return length < 0.001f ? p : float3_add(p, float3_scale(way, (off - apart) / length));
}

// one step: it goes on as it went (keep of it, the rest is lost), pulled by fall, its links put right rounds times
void drape_step(drape_sheet* s, const drape_field* body, float off, float3 fall, float keep, byte rounds) {
    for (int i = 0; i < s->points_count; i++) {
        drape_point* p = &s->points[i];
        const float3 going = float3_scale(float3_sub(p->at, p->was), keep);
        p->was = p->at;
        if (!p->held) {
            p->at = float3_add(p->at, float3_add(going, fall));
        }
    }
    for (byte r = 0; r < rounds; r++) {
        for (int i = 0; i < s->links_count; i++) {
            const drape_link* l = &s->links[i];
            drape_point* a = &s->points[l->a];
            drape_point* b = &s->points[l->b];
            const float3 way = float3_sub(b->at, a->at);
            const float length = float3_length(way), over = length - l->length;
            const float by = over > 0 ? l->pull : l->push;
            if (length < 0.001f || by <= 0 || (a->held && b->held)) {
                continue;
            }
            const float3 move = float3_scale(way, over * by / length / (a->held || b->held ? 1 : 2));
            a->at = a->held ? a->at : float3_add(a->at, move);
            b->at = b->held ? b->at : float3_sub(b->at, move);
        }
    }
    for (int i = 0; i < s->points_count; i++) {
        if (!s->points[i].held) {
            s->points[i].at = drape_out(body, s->points[i].at, off);
        }
    }
}

// how far each cell of a box is from the cells marked 1 in it: a pass over it each way, each cell by the 13 round it already gone over
static void drape_field_make(drape_field* f, const byte* in) {
    const int3 s = f->size;
    const int cells = s.x * s.y * s.z;
    f->apart = malloc((cells + 1) * sizeof(float));
    for (int i = 0; i < cells; i++) {
        f->apart[i] = in[i] ? 0 : 1000;
    }
    static const float lengths[4] = { 0, 1, 1.41421f, 1.73205f };
    for (int way = 1; way >= -1; way -= 2) {
        for (int m = 0; m < s.x; m++)
        for (int n = 0; n < s.y; n++) {
            const int x = way > 0 ? m : s.x - 1 - m, y = way > 0 ? n : s.y - 1 - n;
            float* row = &f->apart[(x * s.y + y) * s.z];
            // (the 4 rows gone over beside it, a whole row at a time, then along its own)
            static const int2 rows[4] = { { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, 1 } };
            for (byte k = 0; k < 4; k++) {
                const int x2 = x - way * rows[k].x, y2 = y - way * rows[k].y;
                if (x2 < 0 || y2 < 0 || x2 >= s.x || y2 >= s.y) {
                    continue;
                }
                const float* by = &f->apart[(x2 * s.y + y2) * s.z];
                const byte across = abs(rows[k].x) + abs(rows[k].y);
                const float straight = lengths[across], slanting = lengths[across + 1];
                for (int z = 1; z < s.z - 1; z++) {
                    const float a = by[z] + straight, b = by[z - 1] + slanting, c = by[z + 1] + slanting;
                    const float d = a < b ? a : b, e = c < row[z] ? c : row[z];
                    row[z] = d < e ? d : e;
                }
            }
            for (int z = 1; z < s.z; z++) {
                const int i = way > 0 ? z : s.z - 1 - z;
                row[i] = float_min(row[i], row[i - way] + 1);
            }
        }
    }
}
