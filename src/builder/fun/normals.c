// Normals: a face's own, flat, till one of these gives its corners theirs

// round over edges that turn less than angle degrees, sharp over the rest: 0 flat again
int builder_normals(builder_geometry* g, const builder_pick* pick, float angle) {
    const int picked = builder_faces_pick(g, pick);
    const float least = cosf(angle * degreesToRadians) - 0.0001f;
    for (int i = 0; i < g->faces_count; i++) {
        builder_face* f = &g->faces[i];
        if (!(f->flags & builder_picked)) {
            continue;
        }
        const float3 normal = builder_face_normal(g, f);
        for (int j = 0; j < f->count; j++) {
            builder_corner* corner = &g->corners[f->first + j];
            float3 sum = float3_zero;
            for (int k = 0; k < g->faces_count; k++) {
                const builder_face* other = &g->faces[k];
                byte on = 0;
                for (int l = 0; l < other->count && !on; l++) {
                    on = g->corners[other->first + l].point == corner->point;
                }
                if (on && float3_dot(builder_face_normal(g, other), normal) >= least) {
                    sum = float3_add(sum, builder_face_area(g, other));
                }
            }
            corner->normal = float3_length(sum) > 0 ? float3_normalize(sum) : normal;
        }
        f->flags = angle > 0 ? f->flags | builder_smooth : f->flags & ~builder_smooth;
    }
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
