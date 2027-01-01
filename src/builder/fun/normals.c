// Normals: a face's own, flat, till one of these gives its corners theirs

// the faces round each point: from firsts by a point, then nexts by a corner, -1 the last. A face that's twice at a point is there once
typedef struct {
    int* firsts;
    int* nexts;
    int* faces;             // a corner's face
} builder_around;

static builder_around builder_around_points(const builder_geometry* g) {
    builder_around around = { builder_new(g->points_count, sizeof(int)), builder_new(g->corners_count, sizeof(int)), builder_new(g->corners_count, sizeof(int)) };
    memset(around.firsts, 0xff, g->points_count * sizeof(int));
    for (int i = g->faces_count - 1; i >= 0; i--) {
        const builder_face* f = &g->faces[i];
        for (int j = f->first; j < f->first + f->count; j++) {
            int* first = &around.firsts[g->corners[j].point];
            around.faces[j] = i;
            if (*first < 0 || around.faces[*first] != i) {
                around.nexts[j] = *first;
                *first = j;
            }
        }
    }
    return around;
}

// round over edges that turn less than angle degrees, sharp over the rest: 0 flat again
int builder_normals(builder_geometry* g, const builder_pick* pick, float angle) {
    const int picked = builder_faces_pick(g, pick);
    const float least = cosf(angle * degreesToRadians) - 0.0001f;
    builder_around around = builder_around_points(g);
    float3* normals = builder_new(g->faces_count, sizeof(float3));
    for (int i = 0; i < g->faces_count; i++) {
        normals[i] = builder_face_normal(g, &g->faces[i]);
    }
    for (int i = 0; i < g->faces_count; i++) {
        builder_face* f = &g->faces[i];
        if (!(f->flags & builder_picked)) {
            continue;
        }
        for (int j = 0; j < f->count; j++) {
            builder_corner* corner = &g->corners[f->first + j];
            float3 sum = float3_zero;
            for (int k = around.firsts[corner->point]; k >= 0; k = around.nexts[k]) {
                const int other = around.faces[k];
                if (float3_dot(normals[other], normals[i]) >= least) {
                    sum = float3_add(sum, builder_face_area(g, &g->faces[other]));
                }
            }
            corner->normal = float3_length(sum) > 0 ? float3_normalize(sum) : normals[i];
        }
        f->flags = angle > 0 ? f->flags | builder_smooth : f->flags & ~builder_smooth;
    }
    zox_free(around.firsts);
    zox_free(around.nexts);
    zox_free(around.faces);
    zox_free(normals);
    return picked;
}

// all one way, or away from a point (a ball's)
int builder_normals_set(builder_geometry* g, const builder_pick* pick, float3 to, byte away) {
    const int picked = builder_faces_pick(g, pick);
    for (int i = 0; i < g->faces_count; i++) {
        builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            builder_corner* corner = &g->corners[f->first + j];
            corner->normal = float3_normalize(away ? float3_sub(g->points[corner->point], to) : to);
        }
        f->flags |= f->flags & builder_picked ? builder_smooth : 0;
    }
    return picked;
}
