// What tests measure of a geometry
// 6 times what's in it: right only if it's closed and every face looks out
static float builder_tst_volume(const builder_geometry* g) {
    float sum = 0;
    for (int i = 0; i < g->faces_count; i++) {
        sum += float3_dot(builder_corner_at(g, &g->faces[i], 0), builder_face_area(g, &g->faces[i])) / 6;
    }
    return sum;
}

static float builder_tst_area(const builder_geometry* g, const builder_pick* pick) {
    float sum = 0;
    for (int i = 0; i < g->faces_count; i++) {
        sum += builder_is_picked(g, &g->faces[i], pick) ? float3_length(builder_face_area(g, &g->faces[i])) * 0.5f : 0;
    }
    return sum;
}

// edges with no face on their other side going the other way: 0 it's closed
static int builder_tst_open(const builder_geometry* g) {
    int open = 0;
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 0; j < f->count; j++) {
            const int a = g->corners[f->first + j].point, b = g->corners[f->first + (j + 1) % f->count].point;
            byte met = 0;
            for (int k = 0; k < g->faces_count && !met; k++) {
                const builder_face* o = &g->faces[k];
                for (int l = 0; l < o->count && !met; l++) {
                    met = g->corners[o->first + l].point == b && g->corners[o->first + (l + 1) % o->count].point == a;
                }
            }
            open += !met;
        }
    }
    return open;
}

static float builder_tst_solid(const builder_geometry* g) {
    float sum = 0;
    for (int i = 0; i < g->solids_count; i++) {
        const float3 half = g->solids[i].box.half;
        sum += 8 * half.x * half.y * half.z;
    }
    return sum;
}

#define builder_tst_is(value, expected, what) zox_tst_check(fabsf((value) - (expected)) < 0.002f * (1 + fabsf(expected)), "%s is [%f], expected [%f]", what, (double) (value), (double) (expected))
#define builder_tst_closed(g, what) zox_tst_check(!builder_tst_open(g), "%s has [%i] open edges", what, builder_tst_open(g))
