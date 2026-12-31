// Faces lying in one place that look the same way: which is seen flickers. What a graph's checked for (builder_overlaps_said, a test's)
#define builder_overlap_least 0.0001f       // square metres of them on each other, under it nobody sees
#define builder_overlap_apart 0.0002f       // metres one's off the other, over it the closer is seen

typedef struct {
    float3 at;                      // the middle of what's on each other
    float3 way;                     // they look
    float area;
    byte a, b;                      // their materials
} builder_overlap_at;

// what two faces share, no corners if they don't
static builder_poly builder_faces_shared(const builder_geometry* g, const builder_face* a, const builder_face* b, float3 normal) {
    builder_poly left = builder_poly_of(g, a), out;
    for (int i = 0; i < b->count && left.count; i++) {
        const float3 from = builder_corner_at(g, b, i), way = float3_normalize(float3_cross(float3_sub(builder_corner_at(g, b, i + 1), from), normal));
        const builder_plane3 edge = { way, float3_dot(from, way) };
        const builder_poly was = left;
        builder_poly_split(&was, &edge, &out, &left);
    }
    return left;
}

static float builder_poly_area(const builder_poly* poly) {
    float3 sum = float3_zero;
    for (int i = 1; i + 1 < poly->count; i++) {
        sum = float3_add(sum, float3_cross(float3_sub(poly->corners[i].at, poly->corners[0].at), float3_sub(poly->corners[i + 1].at, poly->corners[0].at)));
    }
    return float3_length(sum) * 0.5f;
}

// the most largest of them into found, the largest first: how many there are. What's inside of something isn't seen, so isn't one
//  - alike: 0 those of one material aren't either, nor what it stands on
int builder_overlaps(const builder_geometry* g, byte alike, builder_overlap_at* found, int most) {
    float3 low, high;
    builder_bounds(g, &low, &high);
    builder_balls all = builder_balls_of(g);
    int* close = builder_new(g->faces_count, sizeof(int)), *through = builder_new(g->faces_count, sizeof(int));
    int count = 0;
    for (int i = 0; i < g->faces_count; i++) {
        const float3 normal = all.normals[i];
        if (!alike && normal.y < -0.99f && all.centres[i].y < low.y + 0.001f) {
            continue;
        }
        const builder_balls_look look = { .at = all.centres[i], .reach = all.sizes[i] };
        const int others = builder_balls_find(&all, &look, builder_balls_within, close);
        for (int k = 0; k < others; k++) {
            const int j = close[k];
            if (j <= i || (!alike && g->faces[i].material == g->faces[j].material) || float3_dot(normal, all.normals[j]) < 0.9999f || fabsf(float3_dot(float3_sub(all.centres[j], all.centres[i]), normal)) > builder_overlap_apart) {
                continue;
            }
            const builder_poly shared = builder_faces_shared(g, &g->faces[i], &g->faces[j], normal);
            const float area = builder_poly_area(&shared);
            const float3 at = shared.count ? builder_poly_centre(&shared) : float3_zero;
            if (area < builder_overlap_least || builder_balls_contain_surely(&all, float3_add(at, float3_scale(normal, 0.002f)), through)) {
                continue;
            }
            int place = int_min(count, most);
            for (; place > 0 && found[place - 1].area < area; place--) {
                if (place < most) {
                    found[place] = found[place - 1];
                }
            }
            if (place < most) {
                found[place] = (builder_overlap_at) { at, normal, area, g->faces[i].material, g->faces[j].material };
            }
            count++;
        }
    }
    zox_free(close);
    zox_free(through);
    builder_balls_free(&all);
    return count;
}
