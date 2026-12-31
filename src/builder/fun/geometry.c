// count of size bytes each, all 0
static void* builder_new(int count, size_t size) {
    void* data = zox_malloc((count + 1) * size);
    memset(data, 0, (count + 1) * size);
    return data;
}

// room for one more in an array of size each
static void* builder_room(void* data, int count, int* held, size_t size) {
    if (count < *held) {
        return data;
    }
    *held = *held ? *held * 2 : 32;
    return zox_realloc(data, *held * size);
}

int builder_point_add(builder_geometry* g, float3 at) {
    g->points = builder_room(g->points, g->points_count, &g->points_held, sizeof(float3));
    g->points[g->points_count] = at;
    return g->points_count++;
}

// a face with no corners yet, then its corners
builder_face* builder_face_add(builder_geometry* g, byte material, byte flags) {
    g->faces = builder_room(g->faces, g->faces_count, &g->faces_held, sizeof(builder_face));
    g->faces[g->faces_count] = (builder_face) { g->corners_count, 0, material, flags };
    return &g->faces[g->faces_count++];
}

void builder_corner_add(builder_geometry* g, const builder_corner corner) {
    g->corners = builder_room(g->corners, g->corners_count, &g->corners_held, sizeof(builder_corner));
    g->corners[g->corners_count++] = corner;
    g->faces[g->faces_count - 1].count++;
}

void builder_solid_add(builder_geometry* g, float3 centre, float4 rotation, float3 half) {
    g->solids = builder_room(g->solids, g->solids_count, &g->solids_held, sizeof(builder_solid));
    g->solids[g->solids_count++] = (builder_solid) { obb_new(centre, rotation, half), rotation };
}

void builder_geometry_free(builder_geometry* g) {
    zox_free(g->points);
    zox_free(g->corners);
    zox_free(g->faces);
    zox_free(g->solids);
    *g = (builder_geometry) { 0 };
}

// what's in from added to g, its points its own
void builder_geometry_add(builder_geometry* g, const builder_geometry* from) {
    const int points = g->points_count;
    for (int i = 0; i < from->points_count; i++) {
        builder_point_add(g, from->points[i]);
    }
    for (int i = 0; i < from->faces_count; i++) {
        const builder_face face = from->faces[i];
        builder_face_add(g, face.material, face.flags);
        for (int j = 0; j < face.count; j++) {
            builder_corner corner = from->corners[face.first + j];
            corner.point += points;
            builder_corner_add(g, corner);
        }
    }
    for (int i = 0; i < from->solids_count; i++) {
        builder_solid_add(g, from->solids[i].box.centre, from->solids[i].rotation, from->solids[i].box.half);
    }
}

static inline float3 builder_corner_at(const builder_geometry* g, const builder_face* f, int corner) {
    return g->points[g->corners[f->first + corner % f->count].point];
}

float3 builder_face_centre(const builder_geometry* g, const builder_face* f) {
    float3 sum = float3_zero;
    for (int i = 0; i < f->count; i++) {
        sum = float3_add(sum, builder_corner_at(g, f, i));
    }
    return float3_scale(sum, 1.0f / f->count);
}

// the box round it, 0,0,0 of nothing
static void builder_bounds(const builder_geometry* g, float3* low, float3* high) {
    *low = float3_single(g->points_count ? FLT_MAX : 0);
    *high = float3_single(g->points_count ? -FLT_MAX : 0);
    for (int i = 0; i < g->points_count; i++) {
        *low = float3_min(*low, g->points[i]);
        *high = float3_max(*high, g->points[i]);
    }
}

// out of a face, as long as twice its area
static float3 builder_face_area(const builder_geometry* g, const builder_face* f) {
    const float3 from = builder_corner_at(g, f, 0);
    float3 sum = float3_zero;
    for (int i = 1; i + 1 < f->count; i++) {
        sum = float3_add(sum, float3_cross(float3_sub(builder_corner_at(g, f, i), from), float3_sub(builder_corner_at(g, f, i + 1), from)));
    }
    return sum;
}

float3 builder_face_normal(const builder_geometry* g, const builder_face* f) {
    const float3 area = builder_face_area(g, f);
    const float length = float3_length(area);
    return length > 0 ? float3_scale(area, 1 / length) : float3_up;
}

static void builder_flags_clear(builder_geometry* g, byte flags) {
    for (int i = 0; i < g->faces_count; i++) {
        g->faces[i].flags &= ~flags;
    }
}

// lets go of the faces removed and the points no face is on
void builder_tidy(builder_geometry* g) {
    builder_geometry kept = { 0 };
    int* moved = zox_malloc((g->points_count + 1) * sizeof(int));
    memset(moved, -1, (g->points_count + 1) * sizeof(int));
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face face = g->faces[i];
        if (face.flags & builder_removed || face.count < 3) {
            continue;
        }
        builder_face_add(&kept, face.material, face.flags);
        for (int j = 0; j < face.count; j++) {
            builder_corner corner = g->corners[face.first + j];
            if (moved[corner.point] < 0) {
                moved[corner.point] = builder_point_add(&kept, g->points[corner.point]);
            }
            corner.point = moved[corner.point];
            builder_corner_add(&kept, corner);
        }
    }
    zox_free(moved);
    kept.solids = g->solids;
    kept.solids_count = g->solids_count;
    kept.solids_held = g->solids_held;
    g->solids = NULL;
    builder_geometry_free(g);
    *g = kept;
}

typedef struct {
    float3 at;
    int point;
} builder_weld;

static int builder_weld_order(const void* a, const void* b) {
    const float x = ((const builder_weld*) a)->at.x, y = ((const builder_weld*) b)->at.x;
    return x < y ? -1 : x > y;
}

// points in one place made one, so the faces on them are joined: how many are left
#define builder_weld_reach 0.0005f     // metres
int builder_points_weld(builder_geometry* g) {
    const int count = g->points_count;
    builder_weld* order = zox_malloc((count + 1) * sizeof(builder_weld));
    int* same = zox_malloc((count + 1) * sizeof(int));
    for (int i = 0; i < count; i++) {
        order[i] = (builder_weld) { g->points[i], i };
        same[i] = i;
    }
    qsort(order, count, sizeof(builder_weld), builder_weld_order);
    for (int i = 0; i < count; i++) {
        for (int j = i + 1; j < count && order[j].at.x - order[i].at.x <= builder_weld_reach; j++) {
            if (same[order[j].point] == order[j].point && float3_distance(order[i].at, order[j].at) <= builder_weld_reach) {
                same[order[j].point] = same[order[i].point];
            }
        }
    }
    for (int i = 0; i < g->corners_count; i++) {
        g->corners[i].point = same[g->corners[i].point];
    }
    zox_free(order);
    zox_free(same);
    builder_tidy(g);
    return g->points_count;
}
