// Operations on a geometry's faces, those picked (fun/pick.c). What each makes is its last after (builder_last)

// whether another picked face is on the other side of an edge from a to b
static byte builder_edge_inside(const builder_geometry* g, int a, int b) {
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            if (g->corners[f->first + j].point == b && g->corners[f->first + (j + 1) % f->count].point == a) {
                return 1;
            }
        }
    }
    return 0;
}

// how far each point goes so the picked faces on it all go a metre out: a box's corner by its three sides
static float3* builder_points_out(const builder_geometry* g) {
    float3* ways = builder_new(g->points_count, sizeof(float3));
    float3* sums = builder_new(g->points_count, sizeof(float3));
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        const float3 normal = builder_face_normal(g, f);
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            // only what the ways before it don't have already: faces that look one way count once
            const int p = g->corners[f->first + j].point;
            const float has = float3_dot(sums[p], normal);
            sums[p] = has > 0.999f ? sums[p] : float3_add(sums[p], float3_scale(normal, 1 - float_max(0, has)));
        }
    }
    int* faces = builder_new(g->points_count, sizeof(int));
    float* reach = builder_new(g->points_count, sizeof(float));
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        const float3 normal = builder_face_normal(g, f);
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            const int p = g->corners[f->first + j].point;
            reach[p] += float3_dot(sums[p], normal);
            faces[p]++;
        }
    }
    for (int i = 0; i < g->points_count; i++) {
        ways[i] = faces[i] && reach[i] > 0.001f ? float3_scale(sums[i], faces[i] / reach[i]) : float3_zero;
    }
    zox_free(sums);
    zox_free(faces);
    zox_free(reach);
    return ways;
}

// a box of what a face sweeps, if it's one of 4 square corners going straight out of or into it
static void builder_extrude_solid(builder_geometry* g, int face, float3 by) {
    const builder_face* f = &g->faces[face];
    const float3 normal = builder_face_normal(g, f);
    const float distance = float3_dot(by, normal);
    if (f->count != 4 || fabsf(distance) < 0.0001f || float3_distance(by, float3_scale(normal, distance)) > 0.001f) {
        return;
    }
    const float3 a = builder_corner_at(g, f, 0), b = builder_corner_at(g, f, 1), c = builder_corner_at(g, f, 2), d = builder_corner_at(g, f, 3);
    const float3 across = float3_sub(b, a), up = float3_sub(d, a);
    if (fabsf(float3_dot(float3_normalize(across), float3_normalize(up))) > 0.01f || float3_distance(float3_add(b, up), c) > 0.001f) {
        return;
    }
    const float3 middle = float3_add(float3_mid(a, c), float3_scale(by, 0.5f));
    const float4 rotation = quaternion_from_normal_up(normal, up);
    const float3 half = { float3_length(across) * 0.5f, float3_length(up) * 0.5f, fabsf(distance) * 0.5f };
    if (distance > 0) {
        builder_solid_add(g, middle, rotation, half);
        return;
    }
    const obb hole = obb_new(middle, rotation, half);
    builder_solids_cut(g, &hole);
}

// the picked faces moved by distance, as one where they touch, their edges joined to where they were by new sides
//  - along: the way, 0,0,0 each its own way out. Under 0 they're pushed in
int builder_extrude(builder_geometry* g, const builder_pick* pick, float3 along, float distance) {
    const int picked = builder_faces_pick(g, pick), faces = g->faces_count, points = g->points_count;
    const byte own = float3_length(along) < 0.0001f;
    if (!picked) {
        return 0;
    }
    float3* ways = builder_points_out(g);
    builder_flags_clear(g, builder_last);
    for (int i = 0; i < faces; i++) {
        if (g->faces[i].flags & builder_picked) {
            builder_extrude_solid(g, i, float3_scale(own ? builder_face_normal(g, &g->faces[i]) : along, distance));
        }
    }
    int* moved = zox_malloc((points + 1) * sizeof(int));
    for (int i = 0; i < points; i++) {
        const float3 by = float3_scale(own ? ways[i] : along, distance);
        moved[i] = builder_point_add(g, float3_add(g->points[i], by));
    }
    for (int i = 0; i < faces; i++) {
        const builder_face f = g->faces[i];
        for (int j = 0; f.flags & builder_picked && j < f.count; j++) {
            const int a = g->corners[f.first + j].point, b = g->corners[f.first + (j + 1) % f.count].point;
            if (!builder_edge_inside(g, a, b)) {
                const int side[] = { a, b, moved[b], moved[a] };
                builder_face_add(g, f.material, 0);
                for (int k = 0; k < 4; k++) {
                    builder_corner_add(g, (builder_corner) { .point = side[k] });
                }
            }
        }
    }
    for (int i = 0; i < faces; i++) {
        builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            g->corners[f->first + j].point = moved[g->corners[f->first + j].point];
        }
        f->flags = f->flags & builder_picked ? (f->flags | builder_last) & ~builder_picked : f->flags;
    }
    zox_free(ways);
    zox_free(moved);
    builder_tidy(g);
    return picked;
}

// a corner of a face amount metres in from both its edges
static float3 builder_corner_in(const builder_geometry* g, const builder_face* f, int j, float amount) {
    const float3 normal = builder_face_normal(g, f), at = builder_corner_at(g, f, j);
    const float3 in = float3_cross(normal, float3_normalize(float3_sub(at, builder_corner_at(g, f, j + f->count - 1))));
    const float3 out = float3_cross(normal, float3_normalize(float3_sub(builder_corner_at(g, f, j + 1), at)));
    return float3_add(at, float3_scale(float3_add(in, out), amount / float_max(0.1f, 1 + float3_dot(in, out))));
}

// each picked face made smaller by amount metres from its edges, a border round it: a panel's frame, a window's
int builder_inset(builder_geometry* g, const builder_pick* pick, float amount) {
    const int picked = builder_faces_pick(g, pick), faces = g->faces_count;
    builder_flags_clear(g, builder_last);
    for (int i = 0; i < faces; i++) {
        const builder_face f = g->faces[i];
        if (!(f.flags & builder_picked)) {
            continue;
        }
        int inner[builder_face_corners];
        for (int j = 0; j < f.count; j++) {
            inner[j] = builder_point_add(g, builder_corner_in(g, &f, j, amount));
        }
        for (int j = 0; j < f.count; j++) {
            const int next = (j + 1) % f.count;
            const int side[] = { g->corners[f.first + j].point, g->corners[f.first + next].point, inner[next], inner[j] };
            builder_face_add(g, f.material, 0);
            for (int k = 0; k < 4; k++) {
                builder_corner_add(g, (builder_corner) { .point = side[k] });
            }
        }
        for (int j = 0; j < f.count; j++) {
            g->corners[f.first + j].point = inner[j];
        }
        g->faces[i].flags = builder_last;
    }
    return picked;
}

typedef struct {
    int a, b, middle;
} builder_edge;

// the point in the middle of an edge, one for both its faces
static int builder_edge_middle(builder_geometry* g, builder_edge* edges, int* count, int a, int b) {
    const int low = int_min(a, b), high = int_max(a, b);
    for (int i = 0; i < *count; i++) {
        if (edges[i].a == low && edges[i].b == high) {
            return edges[i].middle;
        }
    }
    const int middle = builder_point_add(g, float3_mid(g->points[a], g->points[b]));
    edges[(*count)++] = (builder_edge) { low, high, middle };
    return middle;
}

static builder_corner builder_corner_mid(const builder_corner* a, const builder_corner* b, int point) {
    return (builder_corner) { point, { (a->uv.x + b->uv.x) * 0.5f, (a->uv.y + b->uv.y) * 0.5f }, float3_normalize(float3_add(a->normal, b->normal)),
        (a->dark + b->dark) * 0.5f, (a->shadow + b->shadow) * 0.5f, float3_mid(a->fade, b->fade) };
}

// what's in the middle of a face's corners, on a point
static builder_corner builder_corner_centre(const builder_corner* corners, int count, int point) {
    builder_corner centre = { .point = point };
    for (int i = 0; i < count; i++) {
        const builder_corner* corner = &corners[i];
        centre.uv = (float2) { centre.uv.x + corner->uv.x / count, centre.uv.y + corner->uv.y / count };
        centre.normal = float3_add(centre.normal, corner->normal);
        centre.dark += corner->dark / count;
        centre.shadow += corner->shadow / count;
        centre.fade = float3_add(centre.fade, float3_scale(corner->fade, 1.0f / count));
    }
    centre.normal = float3_normalize(centre.normal);
    return centre;
}

// each picked face in as many of 4 corners as it has: picked faces share the points between them, a face beside them that isn't picked keeps its edge
static int builder_subdivide_once(builder_geometry* g, const builder_pick* pick) {
    const int picked = builder_faces_pick(g, pick), faces = g->faces_count;
    builder_edge* edges = zox_malloc((g->corners_count + 1) * sizeof(builder_edge));
    int count = 0;
    builder_flags_clear(g, builder_last);
    for (int i = 0; i < faces; i++) {
        const builder_face f = g->faces[i];
        if (!(f.flags & builder_picked)) {
            continue;
        }
        builder_corner corners[builder_face_corners], middles[builder_face_corners];
        for (int j = 0; j < f.count; j++) {
            corners[j] = g->corners[f.first + j];
            const builder_corner next = g->corners[f.first + (j + 1) % f.count];
            middles[j] = builder_corner_mid(&corners[j], &next, builder_edge_middle(g, edges, &count, corners[j].point, next.point));
        }
        const builder_corner centre = builder_corner_centre(corners, f.count, builder_point_add(g, builder_face_centre(g, &f)));
        for (int j = 0; j < f.count; j++) {
            builder_face_add(g, f.material, (f.flags & (builder_mapped | builder_smooth)) | builder_last);
            builder_corner_add(g, corners[j]);
            builder_corner_add(g, middles[j]);
            builder_corner_add(g, centre);
            builder_corner_add(g, middles[(j + f.count - 1) % f.count]);
        }
        g->faces[i].flags |= builder_removed;
    }
    zox_free(edges);
    builder_tidy(g);
    return picked;
}

#define builder_subdivide_most 5      // times
int builder_subdivide(builder_geometry* g, const builder_pick* pick, int times) {
    builder_pick again = *pick;
    int picked = 0;
    for (int i = 0; i < int_min(times, builder_subdivide_most); i++) {
        picked = builder_subdivide_once(g, &again);
        again.faces = builder_faces_last;
    }
    return picked;
}

// the points of the picked faces scaled, turned, then moved, from the geometry's 0,0,0; what's solid with them when it's all of it
int builder_transform(builder_geometry* g, const builder_pick* pick, const builder_place* place) {
    const int picked = builder_faces_pick(g, pick);
    byte* moves = builder_new(g->points_count, 1);
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            builder_corner* corner = &g->corners[f->first + j];
            const float3 scale = place->scale;
            const float3 normal = { corner->normal.x * scale.y * scale.z, corner->normal.y * scale.x * scale.z, corner->normal.z * scale.x * scale.y };
            moves[corner->point] = 1;
            corner->normal = f->flags & builder_smooth ? float3_normalize(float4_rotate_float3(place->rotation, normal)) : corner->normal;
        }
    }
    for (int i = 0; i < g->points_count; i++) {
        g->points[i] = moves[i] ? builder_place_point(place, g->points[i]) : g->points[i];
    }
    zox_free(moves);
    for (int i = 0; picked == g->faces_count && i < g->solids_count; i++) {
        g->solids[i] = builder_solid_place(place, &g->solids[i]);
    }
    return picked;
}

// picked faces looking the other way: a box to be in
int builder_flip(builder_geometry* g, const builder_pick* pick) {
    const int picked = builder_faces_pick(g, pick);
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_picked && j < f->count / 2; j++) {
            const builder_corner was = g->corners[f->first + j];
            g->corners[f->first + j] = g->corners[f->first + f->count - 1 - j];
            g->corners[f->first + f->count - 1 - j] = was;
        }
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            g->corners[f->first + j].normal = float3_scale(g->corners[f->first + j].normal, -1);
        }
    }
    return picked;
}

// a copy on the other side of a plane through at: half of something made whole
void builder_mirror(builder_geometry* g, byte axis, float at) {
    builder_geometry other = { 0 };
    builder_geometry_add(&other, g);
    const float3 way = { axis == 0, axis == 1, axis == 2 };
    for (int i = 0; i < other.points_count; i++) {
        other.points[i] = float3_add(other.points[i], float3_scale(way, 2 * (at - float3_dot(other.points[i], way))));
    }
    builder_flip(&other, &builder_pick_all);
    for (int i = 0; i < other.corners_count; i++) {     // flipped twice: only across the plane
        const float3 normal = float3_scale(other.corners[i].normal, -1);
        other.corners[i].normal = float3_sub(normal, float3_scale(way, 2 * float3_dot(normal, way)));
    }
    for (int i = 0; i < other.solids_count; i++) {
        const builder_solid was = other.solids[i];
        const float3 centre = float3_add(was.box.centre, float3_scale(way, 2 * (at - float3_dot(was.box.centre, way))));
        const float4 q = was.rotation;
        // a turn seen in a mirror: about the axis itself the same, about the other two the other way
        const float4 rotation = { axis == 0 ? q.x : -q.x, axis == 1 ? q.y : -q.y, axis == 2 ? q.z : -q.z, q.w };
        other.solids[i] = (builder_solid) { obb_new(centre, rotation, was.box.half), rotation };
    }
    builder_geometry_add(g, &other);
    builder_geometry_free(&other);
}

int builder_delete(builder_geometry* g, const builder_pick* pick) {
    const int picked = builder_faces_pick(g, pick);
    for (int i = 0; i < g->faces_count; i++) {
        g->faces[i].flags |= g->faces[i].flags & builder_picked ? builder_removed : 0;
    }
    builder_tidy(g);
    return picked;
}

// the points of the picked faces pushed out or in, amount metres at most, by the seed and where they are: worn stone, a cave's wall
int builder_roughen(builder_geometry* g, const builder_pick* pick, float amount, uint seed) {
    const int picked = builder_faces_pick(g, pick);
    float3* ways = builder_points_out(g);
    for (int i = 0; i < g->points_count; i++) {
        const float3 at = g->points[i];
        const uint roll = position_seed(seed, (int3) { lroundf(at.x * 1000), lroundf(at.y * 1000), lroundf(at.z * 1000) });
        g->points[i] = float3_add(at, float3_scale(ways[i], amount * ((roll % 2001) / 1000.0f - 1)));
    }
    zox_free(ways);
    return picked;
}

// two faces on the same points looking at each other, between two shapes joined: neither is seen
static byte builder_faces_meet(const builder_geometry* g, const builder_face* a, const builder_face* b) {
    if (a->count != b->count) {
        return 0;
    }
    for (int i = 0; i < a->count; i++) {
        byte met = 0;
        for (int j = 0; j < b->count && !met; j++) {
            met = g->corners[a->first + i].point == g->corners[b->first + j].point;
        }
        if (!met) {
            return 0;
        }
    }
    return float3_dot(builder_face_normal(g, a), builder_face_normal(g, b)) < 0;
}

// all of it made one surface: points in one place are one, and what's hidden between two shapes that meet is gone
void builder_join(builder_geometry* g) {
    builder_points_weld(g);
    for (int i = 0; i < g->faces_count; i++) {
        for (int j = i + 1; j < g->faces_count; j++) {
            builder_face* a = &g->faces[i];
            builder_face* b = &g->faces[j];
            if (!((a->flags | b->flags) & builder_removed) && builder_faces_meet(g, a, b)) {
                a->flags |= builder_removed;
                b->flags |= builder_removed;
            }
        }
    }
    builder_tidy(g);
}
