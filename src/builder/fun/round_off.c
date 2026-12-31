// Edges taken off a shape that's closed: beveled, or its faces rounded into each other
typedef struct {
    int a, b;                           // its points, the lower first
    int corner, face;                   // the one that starts it, in all of its geometry's
} builder_side;

static int builder_side_order(const void* a, const void* b) {
    const builder_side* x = a, *y = b;
    return x->a != y->a ? (x->a < y->a ? -1 : 1) : x->b != y->b ? (x->b < y->b ? -1 : 1) : x->corner < y->corner ? -1 : 1;
}

// for each corner the one that starts the same edge from its other side, -1 there's none: its face ends there. The caller frees it
static int* builder_sides_across(const builder_geometry* g) {
    builder_side* sides = zox_malloc((g->corners_count + 1) * sizeof(builder_side));
    int* across = zox_malloc((g->corners_count + 1) * sizeof(int));
    int count = 0;
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 0; j < f->count; j++) {
            const int a = g->corners[f->first + j].point, b = g->corners[f->first + (j + 1) % f->count].point;
            sides[count++] = (builder_side) { int_min(a, b), int_max(a, b), f->first + j, i };
        }
    }
    qsort(sides, count, sizeof(builder_side), builder_side_order);
    memset(across, -1, (g->corners_count + 1) * sizeof(int));
    for (int i = 0; i + 1 < count; i++) {
        const builder_side* x = &sides[i], *y = &sides[i + 1];
        const byte pair = x->a == y->a && x->b == y->b && g->corners[x->corner].point != g->corners[y->corner].point;
        const byte more = i + 2 < count && sides[i + 2].a == x->a && sides[i + 2].b == x->b;
        if (pair && !more) {
            across[x->corner] = y->corner;
            across[y->corner] = x->corner;
            i++;
        } else {
            while (i + 1 < count && sides[i + 1].a == x->a && sides[i + 1].b == x->b) {
                i++;
            }
        }
    }
    zox_free(sides);
    return across;
}

// for each corner its face
static int* builder_corner_faces(const builder_geometry* g) {
    int* faces = zox_malloc((g->corners_count + 1) * sizeof(int));
    for (int i = 0; i < g->faces_count; i++) {
        for (int j = 0; j < g->faces[i].count; j++) {
            faces[g->faces[i].first + j] = i;
        }
    }
    return faces;
}

static int builder_corner_next(const builder_geometry* g, const int* faces, int corner, int by) {
    const builder_face* f = &g->faces[faces[corner]];
    return f->first + (corner - f->first + f->count + by) % f->count;
}

// every edge cut off amount metres in on both its faces, its last what's there in their place: 0 it isn't closed, and is as it was
byte builder_bevel(builder_geometry* g, float amount) {
    builder_points_weld(g);
    int* across = builder_sides_across(g), *faces = builder_corner_faces(g);
    byte closed = g->corners_count > 0;
    for (int i = 0; i < g->corners_count; i++) {
        closed &= across[i] >= 0;
    }
    builder_geometry out = { 0 };
    for (int i = 0; closed && i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        builder_face_add(&out, f->material, f->flags & ~builder_last);
        for (int j = 0; j < f->count; j++) {
            builder_corner corner = g->corners[f->first + j];
            corner.point = builder_point_add(&out, builder_corner_in(g, f, j, amount));     // a point a corner: its number is the corner's
            builder_corner_add(&out, corner);
        }
    }
    byte* done = builder_new(g->corners_count, 1);
    for (int i = 0; closed && i < g->corners_count; i++) {
        const int other = across[i], next = builder_corner_next(g, faces, i, 1), other_next = builder_corner_next(g, faces, other, 1);
        const byte material = g->faces[faces[i]].material;
        if (i < other) {
            const int strip[] = { next, i, other_next, other };
            builder_face_add(&out, material, builder_last);
            for (int k = 0; k < 4; k++) {
                builder_corner_add(&out, (builder_corner) { .point = strip[k] });
            }
        }
        // round the point it's on, a corner a face there: across the edge before each
        int round[builder_face_corners], count = 0;
        for (int at = i; !done[at] && count < builder_face_corners; at = across[builder_corner_next(g, faces, at, -1)]) {
            done[at] = 1;
            round[count++] = at;
        }
        if (count > 2) {
            builder_face_add(&out, material, builder_last);
            for (int k = 0; k < count; k++) {
                builder_corner_add(&out, (builder_corner) { .point = round[k] });
            }
        }
    }
    zox_free(done);
    zox_free(across);
    zox_free(faces);
    if (closed) {
        out.solids = g->solids;
        out.solids_count = g->solids_count;
        out.solids_held = g->solids_held;
        g->solids = NULL;
        builder_geometry_free(g);
        *g = out;
        builder_points_weld(g);
    }
    return closed;
}

// each face in as many of 4 corners as it has, their points drawn in to the faces round them (Catmull and Clark's): an edge of one face stays where it is
static void builder_smooth_once(builder_geometry* g) {
    int* across = builder_sides_across(g), *faces = builder_corner_faces(g);
    const int points = g->points_count, corners = g->corners_count;
    float3* centres = zox_malloc((g->faces_count + 1) * sizeof(float3));
    float3* around = builder_new(points, sizeof(float3));         // its faces' centres and its edges' middles, summed
    float3* ends = builder_new(points, sizeof(float3));           // the middles of its edges with one face
    int* count = builder_new(points, sizeof(int)), *open = builder_new(points, sizeof(int));
    int* middles = zox_malloc((corners + 1) * sizeof(int));
    builder_geometry out = { 0 };
    for (int i = 0; i < g->faces_count; i++) {
        centres[i] = builder_face_centre(g, &g->faces[i]);
    }
    for (int i = 0; i < points; i++) {
        builder_point_add(&out, g->points[i]);
    }
    for (int i = 0; i < corners; i++) {
        const int a = g->corners[i].point, b = g->corners[builder_corner_next(g, faces, i, 1)].point;
        const float3 middle = float3_mid(g->points[a], g->points[b]);
        if (across[i] >= 0 && across[i] < i) {
            middles[i] = middles[across[i]];
        } else {
            middles[i] = builder_point_add(&out, across[i] < 0 ? middle : float3_mid(middle, float3_mid(centres[faces[i]], centres[faces[across[i]]])));
        }
        if (across[i] < 0) {
            ends[a] = float3_add(ends[a], middle);
            ends[b] = float3_add(ends[b], middle);
            open[a]++;
            open[b]++;
        }
        // a closed point has as many edges as faces, each edge starting at it once
        around[a] = float3_add(around[a], float3_add(centres[faces[i]], float3_scale(middle, 2)));
        count[a]++;
    }
    for (int i = 0; i < points; i++) {
        const float n = count[i];
        if (open[i]) {
            out.points[i] = open[i] == 2 ? float3_add(float3_scale(g->points[i], 0.5f), float3_scale(ends[i], 0.25f)) : g->points[i];
        } else if (count[i]) {
            out.points[i] = float3_scale(float3_add(float3_scale(around[i], 1 / n), float3_scale(g->points[i], n - 3)), 1 / n);
        }
    }
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face f = g->faces[i];
        const builder_corner* own = &g->corners[f.first];
        const builder_corner centre = builder_corner_centre(own, f.count, builder_point_add(&out, centres[i]));
        for (int j = 0; j < f.count; j++) {
            const int before = (j + f.count - 1) % f.count;
            const builder_corner next = builder_corner_mid(&own[j], &own[(j + 1) % f.count], middles[f.first + j]);
            const builder_corner last = builder_corner_mid(&own[before], &own[j], middles[f.first + before]);
            builder_face_add(&out, f.material, (f.flags & builder_mapped) | builder_last | builder_smooth);
            builder_corner_add(&out, own[j]);
            builder_corner_add(&out, next);
            builder_corner_add(&out, centre);
            builder_corner_add(&out, last);
        }
    }
    out.solids = g->solids;
    out.solids_count = g->solids_count;
    out.solids_held = g->solids_held;
    g->solids = NULL;
    builder_geometry_free(g);
    *g = out;
    zox_free(across);
    zox_free(faces);
    zox_free(centres);
    zox_free(around);
    zox_free(ends);
    zox_free(count);
    zox_free(open);
    zox_free(middles);
}

// a corner's normal that of all the faces on its point
static void builder_normals_round(builder_geometry* g) {
    float3* sums = builder_new(g->points_count, sizeof(float3));
    for (int i = 0; i < g->faces_count; i++) {
        const float3 area = builder_face_area(g, &g->faces[i]);
        for (int j = 0; j < g->faces[i].count; j++) {
            const int point = g->corners[g->faces[i].first + j].point;
            sums[point] = float3_add(sums[point], area);
        }
    }
    for (int i = 0; i < g->corners_count; i++) {
        g->corners[i].normal = float3_normalize(sums[g->corners[i].point]);
    }
    zox_free(sums);
}

#define builder_smooth_most 4               // times
#define builder_smooth_faces 40000          // it's stopped before there are more
// rounded times over, its corners' normals round too. A blocky shape made of few faces is what it starts from
void builder_smooth_off(builder_geometry* g, int times) {
    builder_points_weld(g);
    for (int i = 0; i < int_min(times, builder_smooth_most) && g->corners_count <= builder_smooth_faces; i++) {
        builder_smooth_once(g);
    }
    builder_normals_round(g);
}
