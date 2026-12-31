// Faces cut along planes: slice makes new edges across a shape (a band to colour), cut takes a box out of it (a doorway, a window)
#define builder_split_reach 0.0005f   // metres a point is on a plane by

typedef struct {
    builder_corner corner;
    float3 at;
} builder_poly_corner;

// a face by itself, its points its own
typedef struct {
    builder_poly_corner corners[builder_face_corners];
    int count;
    byte material, flags;
} builder_poly;

typedef struct {
    float3 normal;
    float at;
} builder_plane3;

static builder_poly builder_poly_of(const builder_geometry* g, const builder_face* f) {
    builder_poly poly = { .count = f->count, .material = f->material, .flags = f->flags };
    for (int i = 0; i < f->count; i++) {
        poly.corners[i] = (builder_poly_corner) { g->corners[f->first + i], builder_corner_at(g, f, i) };
    }
    return poly;
}

static void builder_poly_add(builder_geometry* g, const builder_poly* poly) {
    if (poly->count < 3) {
        return;
    }
    builder_face_add(g, poly->material, poly->flags);
    for (int i = 0; i < poly->count; i++) {
        builder_corner corner = poly->corners[i].corner;
        corner.point = builder_point_add(g, poly->corners[i].at);
        builder_corner_add(g, corner);
    }
}

static void builder_poly_push(builder_poly* poly, const builder_poly_corner* corner) {
    if (poly->count < builder_face_corners) {
        poly->corners[poly->count++] = *corner;
    }
}

static builder_poly_corner builder_poly_between(const builder_poly_corner* a, const builder_poly_corner* b, float t) {
    return (builder_poly_corner) { { 0, { a->corner.uv.x + (b->corner.uv.x - a->corner.uv.x) * t, a->corner.uv.y + (b->corner.uv.y - a->corner.uv.y) * t },
        float3_normalize(float3_lerp(a->corner.normal, b->corner.normal, t)), a->corner.dark + (b->corner.dark - a->corner.dark) * t,
        a->corner.shadow + (b->corner.shadow - a->corner.shadow) * t, float3_lerp(a->corner.fade, b->corner.fade, t) }, float3_lerp(a->at, b->at, t) };
}

// what's of poly before the plane (the way it looks) and behind it, either with no corners if there's none. One in the plane is behind it
static void builder_poly_split(const builder_poly* poly, const builder_plane3* plane, builder_poly* before, builder_poly* behind) {
    float far_before = 0, far_behind = 0;
    *before = *behind = (builder_poly) { .material = poly->material, .flags = poly->flags };
    for (int i = 0; i < poly->count; i++) {
        const float d = float3_dot(poly->corners[i].at, plane->normal) - plane->at;
        far_before = float_max(far_before, d);
        far_behind = float_min(far_behind, d);
    }
    if (far_before <= builder_split_reach || far_behind >= -builder_split_reach) {
        *(far_before <= builder_split_reach ? behind : before) = *poly;
        return;
    }
    for (int i = 0; i < poly->count; i++) {
        const builder_poly_corner* a = &poly->corners[i];
        const builder_poly_corner* b = &poly->corners[(i + 1) % poly->count];
        const float from = float3_dot(a->at, plane->normal) - plane->at, to = float3_dot(b->at, plane->normal) - plane->at;
        if (from >= -builder_split_reach) {
            builder_poly_push(before, a);
        }
        if (from <= builder_split_reach) {
            builder_poly_push(behind, a);
        }
        if ((from > builder_split_reach && to < -builder_split_reach) || (from < -builder_split_reach && to > builder_split_reach)) {
            const builder_poly_corner middle = builder_poly_between(a, b, from / (from - to));
            builder_poly_push(before, &middle);
            builder_poly_push(behind, &middle);
        }
    }
}

// every picked face the plane goes through made two, its last the ones before it
int builder_slice(builder_geometry* g, const builder_pick* pick, float3 at, float3 normal) {
    const builder_plane3 plane = { float3_normalize(normal), float3_dot(at, float3_normalize(normal)) };
    builder_faces_pick(g, pick);
    builder_flags_clear(g, builder_last);
    const int faces = g->faces_count;
    int count = 0;
    for (int i = 0; i < faces; i++) {
        const builder_poly poly = builder_poly_of(g, &g->faces[i]);
        builder_poly before, behind;
        builder_poly_split(&poly, &plane, &before, &behind);
        if (!(g->faces[i].flags & builder_picked) || !before.count) {
            continue;
        }
        if (!behind.count) {
            g->faces[i].flags |= builder_last;
            continue;
        }
        before.flags |= builder_last;
        builder_poly_add(g, &before);
        builder_poly_add(g, &behind);
        g->faces[i].flags |= builder_removed;
        count++;
    }
    builder_points_weld(g);
    return count;
}

// the box's solid part taken out of what's solid
void builder_solids_cut(builder_geometry* g, const obb* hole) {
    const int count = g->solids_count;
    builder_solid* was = g->solids;
    g->solids = NULL;
    g->solids_count = g->solids_held = 0;
    for (int i = 0; i < count; i++) {
        float3 normal;
        float depth;
        obb left[6];
        if (!obb_contact(&was[i].box, hole, &normal, &depth) || depth < builder_split_reach) {
            builder_solid_add(g, was[i].box.centre, was[i].rotation, was[i].box.half);
            continue;
        }
        const int pieces = obb_cut(&was[i].box, hole, left);
        for (int j = 0; j < pieces; j++) {
            builder_solid_add(g, left[j].centre, was[i].rotation, left[j].half);
        }
    }
    zox_free(was);
}

// whether a point in a face's plane is on the face
static byte builder_face_has(const builder_geometry* g, const builder_face* f, float3 normal, float3 point) {
    for (int i = 0; i < f->count; i++) {
        const float3 a = builder_corner_at(g, f, i);
        if (float3_dot(float3_cross(float3_sub(builder_corner_at(g, f, i + 1), a), float3_sub(point, a)), normal) < 0) {
            return 0;
        }
    }
    return 1;
}

// is a point inside: faces a line from it goes out through, less those it goes in through (shapes in each other are both counted)
byte builder_contains(const builder_geometry* g, float3 point) {
    const float3 way = { 0.5377f, 0.6413f, 0.5472f };       // along nothing that's built
    int through = 0;
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        const float3 normal = builder_face_normal(g, f);
        const float facing = float3_dot(normal, way);
        const float distance = fabsf(facing) > 0.00001f ? float3_dot(float3_sub(builder_corner_at(g, f, 0), point), normal) / facing : -1;
        if (distance <= 0) {
            continue;
        }
        const byte in = builder_face_has(g, f, normal, float3_add(point, float3_scale(way, distance)));
        through += in ? (facing > 0 ? 1 : -1) : 0;
    }
    return through > 0;
}

// What a cut takes out: an outline up through a box, so a doorway can be arched and a window round
enum { builder_hole_box, builder_hole_arch, builder_hole_round };
static const char* const builder_hole_words[] = { "box", "arch", "round", NULL };
#define builder_hole_bends 12        // an arch's sides
#define builder_hole_most (builder_hole_bends * 2 + 2)
#define builder_hole_strips 6        // boxes what's solid is cut by, for a curve

typedef struct {
    builder_plane3 planes[builder_hole_most];
    builder_poly sides[builder_hole_most];     // looking into it
    obb solids[builder_hole_strips + 1];
    int count, solids_count;
} builder_hole;

// its outline round its middle, anticlockwise seen from the north
static int builder_hole_outline(float2 half, byte shape, float2* points) {
    int count = 0;
    if (shape != builder_hole_round) {
        points[count++] = (float2) { -half.x, -half.y };
        points[count++] = (float2) { half.x, -half.y };
    }
    if (shape == builder_hole_box) {
        points[count++] = (float2) { half.x, half.y };
        points[count++] = (float2) { -half.x, half.y };
        return count;
    }
    const byte round = shape == builder_hole_round;
    const float rise = round ? half.y : float_min(half.x, half.y * 2 - 0.01f);
    const int bends = builder_hole_bends * (round ? 2 : 1);
    for (int i = 0; i < bends + !round; i++) {
        const float turn = i * (float) M_PI / builder_hole_bends;
        points[count++] = (float2) { cosf(turn) * half.x, (round ? 0 : half.y - rise) + sinf(turn) * rise };
    }
    return count;
}

static float3 builder_hole_point(float3 middle, float4 rotation, float x, float y, float z) {
    return float3_add(middle, float4_rotate_float3(rotation, (float3) { x, y, z }));
}

static void builder_hole_side(builder_hole* hole, builder_poly side, float3 out) {
    side.flags = builder_last;
    hole->planes[hole->count] = (builder_plane3) { out, float3_dot(out, side.corners[0].at) };
    hole->sides[hole->count++] = side;
}

// at the middle of its bottom, turned about its own middle
builder_hole builder_hole_of(float3 at, float3 size, float4 rotation, byte shape) {
    builder_hole hole = { 0 };
    float2 points[builder_hole_most];
    const float3 half = float3_scale(size, 0.5f), middle = { at.x, at.y + half.y, at.z };
    const int count = builder_hole_outline((float2) { half.x, half.y }, shape, points);
    builder_poly south = { .count = count }, north = { .count = count };
    for (int i = 0; i < count; i++) {
        const float2 a = points[i], b = points[(i + 1) % count];
        builder_poly side = { .count = 4 };
        side.corners[0].at = builder_hole_point(middle, rotation, b.x, b.y, -half.z);
        side.corners[1].at = builder_hole_point(middle, rotation, a.x, a.y, -half.z);
        side.corners[2].at = builder_hole_point(middle, rotation, a.x, a.y, half.z);
        side.corners[3].at = builder_hole_point(middle, rotation, b.x, b.y, half.z);
        builder_hole_side(&hole, side, float4_rotate_float3(rotation, float3_normalize((float3) { b.y - a.y, a.x - b.x, 0 })));
        south.corners[i].at = side.corners[1].at;
        north.corners[count - 1 - i].at = side.corners[2].at;
    }
    builder_hole_side(&hole, south, float4_rotate_float3(rotation, (float3) { 0, 0, -1 }));
    builder_hole_side(&hole, north, float4_rotate_float3(rotation, (float3) { 0, 0, 1 }));
    // its straight part a box, its curve strips as wide as their middles
    const float curve = shape == builder_hole_box ? 0 : shape == builder_hole_round ? size.y : float_min(half.x, size.y - 0.01f), straight = size.y - curve;
    if (straight > 0.001f) {
        hole.solids[hole.solids_count++] = obb_new(builder_hole_point(middle, rotation, 0, straight * 0.5f - half.y, 0), rotation, (float3) { half.x, straight * 0.5f, half.z });
    }
    for (int i = 0; i < builder_hole_strips && curve > 0; i++) {
        const float up = (i + 0.5f) / builder_hole_strips, from = shape == builder_hole_round ? up * 2 - 1 : up;
        hole.solids[hole.solids_count++] = obb_new(builder_hole_point(middle, rotation, 0, straight - half.y + up * curve, 0), rotation,
            (float3) { half.x * sqrtf(1 - from * from), curve * 0.5f / builder_hole_strips, half.z });
    }
    return hole;
}

typedef struct {
    float3 low, high;
} builder_bound;

static builder_bound builder_poly_bound(const builder_poly* poly) {
    builder_bound bound = { float3_single(FLT_MAX), float3_single(-FLT_MAX) };
    for (int i = 0; i < poly->count; i++) {
        bound.low = float3_min(bound.low, poly->corners[i].at);
        bound.high = float3_max(bound.high, poly->corners[i].at);
    }
    return bound;
}

static byte builder_bounds_meet(const builder_bound* a, const builder_bound* b) {
    const float reach = builder_split_reach;
    return a->low.x <= b->high.x + reach && b->low.x <= a->high.x + reach && a->low.y <= b->high.y + reach && b->low.y <= a->high.y + reach &&
        a->low.z <= b->high.z + reach && b->low.z <= a->high.z + reach;
}

static float3 builder_poly_centre(const builder_poly* poly) {
    float3 sum = float3_zero;
    for (int i = 0; i < poly->count; i++) {
        sum = float3_add(sum, float3_scale(poly->corners[i].at, 1.0f / poly->count));
    }
    return sum;
}

// pieces (builder_pieces_most of them, the first there) cut by each face of g that's by them: how many there are. None goes through g's surface after
#define builder_pieces_most 256
static int builder_pieces_cut(const builder_geometry* g, builder_poly* pieces) {
    int count = 1;
    for (int i = 0; i < g->faces_count; i++) {
        const builder_poly face = builder_poly_of(g, &g->faces[i]);
        const builder_bound by = builder_poly_bound(&face);
        const float3 normal = builder_face_normal(g, &g->faces[i]);
        const builder_plane3 plane = { normal, float3_dot(normal, face.corners[0].at) };
        const int was = count;
        for (int j = 0; j < was && count < builder_pieces_most; j++) {
            const builder_bound bound = builder_poly_bound(&pieces[j]);
            builder_poly before, behind;
            if (!builder_bounds_meet(&bound, &by)) {
                continue;
            }
            builder_poly_split(&pieces[j], &plane, &before, &behind);
            if (before.count && behind.count) {
                pieces[j] = before;
                pieces[count++] = behind;
            }
        }
    }
    return count;
}

// the parts of a side of the hole that are in what's cut, added to cut
static int builder_hole_side_cut(const builder_geometry* g, builder_geometry* cut, const builder_poly* side, float3 out) {
    builder_poly* pieces = zox_malloc(builder_pieces_most * sizeof(builder_poly));
    pieces[0] = *side;
    const int count = builder_pieces_cut(g, pieces);
    int added = 0;
    for (int i = 0; i < count; i++) {
        if (builder_contains(g, float3_add(builder_poly_centre(&pieces[i]), float3_scale(out, builder_split_reach * 4)))) {
            builder_poly_add(cut, &pieces[i]);
            added++;
        }
    }
    zox_free(pieces);
    return added;
}

// a hole taken out of closed shapes: the faces in it are gone, those it goes through are cut, and its sides are there where it's in them (its last).
//  How many of those there are: 0 it didn't touch them
int builder_cut(builder_geometry* g, const builder_hole* hole) {
    builder_geometry cut = { 0 };
    const builder_plane3* planes = hole->planes;
    int changed = 0;
    builder_flags_clear(g, builder_last);
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        const float3 normal = builder_face_normal(g, f);
        builder_poly left = builder_poly_of(g, f), outside[builder_hole_most];
        int count = 0;
        for (int j = 0; j < hole->count && left.count; j++) {
            builder_poly behind;
            builder_poly_split(&left, &planes[j], &outside[count], &behind);
            // against its side from outside: another shape's, not cut
            const byte beside = behind.count && fabsf(float3_dot(builder_corner_at(g, f, 0), planes[j].normal) - planes[j].at) <= builder_split_reach &&
                float3_dot(normal, planes[j].normal) < -0.999f;
            if (beside) {
                outside[count] = behind;
                behind.count = 0;
            }
            count += outside[count].count > 0;
            left = behind;
        }
        if (!left.count) {      // none of it is in the hole: as it was
            const builder_poly whole = builder_poly_of(g, f);
            builder_poly_add(&cut, &whole);
            continue;
        }
        for (int j = 0; j < count; j++) {
            builder_poly_add(&cut, &outside[j]);
        }
        changed++;
    }
    int sides = 0;
    for (int i = 0; i < hole->count && g->faces_count; i++) {
        builder_poly side = hole->sides[i];
        side.material = g->faces[0].material;
        sides += builder_hole_side_cut(g, &cut, &side, planes[i].normal);
    }
    if (!changed && !sides) {
        builder_geometry_free(&cut);
        return 0;
    }
    for (int i = 0; i < hole->solids_count; i++) {
        builder_solids_cut(g, &hole->solids[i]);
    }
    cut.solids = g->solids;
    cut.solids_count = g->solids_count;
    cut.solids_held = g->solids_held;
    g->solids = NULL;
    builder_geometry_free(g);
    *g = cut;
    builder_points_weld(g);
    return sides;
}
