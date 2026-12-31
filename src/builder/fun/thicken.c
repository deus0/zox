// A surface given a wall's thickness: a hood, a cup, a plate of any bend. Of a closed shape, one with a face deleted, it's a shell

// how far each point goes for its faces to be a metre further in, out of the middle of them
static float3* builder_points_ways(const builder_geometry* g) {
    float3* ways = builder_new(g->points_count, sizeof(float3));
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        const float3 normal = builder_face_normal(g, f);
        for (int j = 0; j < f->count; j++) {        // by its angle there, or a side cut in two would count twice
            const float3 at = builder_corner_at(g, f, j);
            const float3 a = float3_normalize(float3_sub(builder_corner_at(g, f, j + 1), at)), b = float3_normalize(float3_sub(builder_corner_at(g, f, j + f->count - 1), at));
            float3* way = &ways[g->corners[f->first + j].point];
            *way = float3_add(*way, float3_scale(normal, acosf(float_max(-1, float_min(1, float3_dot(a, b))))));
        }
    }
    float* least = builder_new(g->points_count, sizeof(float));
    for (int i = 0; i < g->points_count; i++) {
        ways[i] = float3_normalize(ways[i]);
        least[i] = 1;
    }
    for (int i = 0; i < g->faces_count; i++) {
        const float3 normal = builder_face_normal(g, &g->faces[i]);
        for (int j = 0; j < g->faces[i].count; j++) {
            const int point = g->corners[g->faces[i].first + j].point;
            least[point] = float_min(least[point], float3_dot(normal, ways[point]));
        }
    }
    for (int i = 0; i < g->points_count; i++) {
        ways[i] = float3_scale(ways[i], 1 / float_max(0.35f, least[i]));
    }
    zox_free(least);
    return ways;
}

// amount metres in from its faces, under 0 out from them. Its last are the sides along its open edges
void builder_thicken(builder_geometry* g, float amount) {
    builder_points_weld(g);
    const int points = g->points_count, faces = g->faces_count;
    int* across = builder_sides_across(g);
    float3* ways = builder_points_ways(g);
    builder_flags_clear(g, builder_last);
    for (int i = 0; i < points; i++) {
        builder_point_add(g, float3_sub(g->points[i], float3_scale(ways[i], amount)));
    }
    for (int i = 0; i < faces; i++) {
        const builder_face face = g->faces[i];
        builder_face_add(g, face.material, face.flags);
        for (int j = face.count - 1; j >= 0; j--) {
            builder_corner corner = g->corners[face.first + j];
            corner.point += points;
            corner.normal = float3_scale(corner.normal, -1);
            builder_corner_add(g, corner);
        }
    }
    for (int i = 0; i < faces; i++) {
        const builder_face face = g->faces[i];
        for (int j = 0; j < face.count; j++) {
            const int a = g->corners[face.first + j].point, b = g->corners[face.first + (j + 1) % face.count].point;
            if (across[face.first + j] < 0) {
                const int around[4] = { b, a, a + points, b + points };
                builder_face_add(g, face.material, builder_last);
                for (int k = 0; k < 4; k++) {
                    builder_corner_add(g, (builder_corner) { .point = around[k] });
                }
            }
        }
    }
    zox_free(across);
    zox_free(ways);
    if (amount < 0) {       // its inside is the one it had
        builder_flip(g, &builder_pick_all);
    }
}
