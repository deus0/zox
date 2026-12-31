// Where a texture is on the faces. Till one of these says, it's on them from the way each looks, a metre a tile (builder_map_box)
enum { builder_map_box, builder_map_face, builder_map_round };
static const char* const builder_map_words[] = { "box", "face", "round", NULL };

// from the side it's seen from, in metres: it goes on from a face to the next one that looks the same way
static float2 builder_uv_box(float3 at, float3 normal) {
    const byte axis = float3_main_axis(normal);
    return axis == 0 ? (float2) { normal.x > 0 ? -at.z : at.z, at.y } :
        axis == 1 ? (float2) { at.x, normal.y > 0 ? -at.z : at.z } : (float2) { normal.z > 0 ? at.x : -at.x, at.y };
}

// once over a face, its first edge along the bottom
static void builder_map_whole(builder_geometry* g, const builder_face* f) {
    const float3 from = builder_corner_at(g, f, 0), u = float3_normalize(float3_sub(builder_corner_at(g, f, 1), from)), v = float3_cross(builder_face_normal(g, f), u);
    float2 low = { FLT_MAX, FLT_MAX }, high = { -FLT_MAX, -FLT_MAX };
    for (int i = 0; i < f->count; i++) {
        const float3 d = float3_sub(builder_corner_at(g, f, i), from);
        const float2 uv = { float3_dot(d, u), float3_dot(d, v) };
        low = (float2) { float_min(low.x, uv.x), float_min(low.y, uv.y) };
        high = (float2) { float_max(high.x, uv.x), float_max(high.y, uv.y) };
        g->corners[f->first + i].uv = uv;
    }
    for (int i = 0; i < f->count; i++) {
        float2* uv = &g->corners[f->first + i].uv;
        *uv = (float2) { (uv->x - low.x) / float_max(high.x - low.x, 0.0001f), (uv->y - low.y) / float_max(high.y - low.y, 0.0001f) };
    }
}

// round the y axis through the geometry's 0,0,0, a whole number of tiles a turn so it meets itself
static void builder_map_round_face(builder_geometry* g, const builder_face* f, float size) {
    const float3 middle = builder_face_centre(g, f);
    const float turn = atan2f(middle.x, middle.z);
    for (int i = 0; i < f->count; i++) {
        const float3 at = builder_corner_at(g, f, i);
        float by = atan2f(at.x, at.z) - turn;
        by += by > (float) M_PI ? -2 * (float) M_PI : by < -(float) M_PI ? 2 * (float) M_PI : 0;
        const float round = sqrtf(middle.x * middle.x + middle.z * middle.z) * 2 * (float) M_PI;
        const float tiles = float_max(1, roundf(round / size));
        g->corners[f->first + i].uv = (float2) { (turn + by) / (2 * (float) M_PI) * tiles, at.y / size };
    }
}

// size: metres a tile is
int builder_uv_map(builder_geometry* g, const builder_pick* pick, byte way, float size) {
    const int picked = builder_faces_pick(g, pick);
    size = size > 0 ? size : 1;
    for (int i = 0; i < g->faces_count; i++) {
        builder_face* f = &g->faces[i];
        if (!(f->flags & builder_picked)) {
            continue;
        }
        const float3 normal = builder_face_normal(g, f);
        if (way == builder_map_face) {
            builder_map_whole(g, f);
        } else if (way == builder_map_round && fabsf(normal.y) < builder_faces_facing) {
            builder_map_round_face(g, f, size);
        } else {
            for (int j = 0; j < f->count; j++) {
                const float2 uv = builder_uv_box(builder_corner_at(g, f, j), normal);
                g->corners[f->first + j].uv = (float2) { uv.x / size, uv.y / size };
            }
        }
        f->flags |= builder_mapped;
    }
    return picked;
}

// those with no uvs of their own given them
void builder_uv_fill(builder_geometry* g) {
    for (int i = 0; i < g->faces_count; i++) {
        builder_face* f = &g->faces[i];
        for (int j = 0; !(f->flags & builder_mapped) && j < f->count; j++) {
            g->corners[f->first + j].uv = builder_uv_box(builder_corner_at(g, f, j), builder_face_normal(g, f));
        }
        f->flags |= builder_mapped;
    }
}

// each picked face's corners the ones given, in their order, from the first again when it has more
int builder_uv_set(builder_geometry* g, const builder_pick* pick, const float2* uvs, int count) {
    const int picked = count ? builder_faces_pick(g, pick) : 0;
    for (int i = 0; picked && i < g->faces_count; i++) {
        builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            g->corners[f->first + j].uv = uvs[j % count];
        }
        f->flags |= f->flags & builder_picked ? builder_mapped : 0;
    }
    return picked;
}

// a texture made scale times as large on the picked faces, turned degrees and moved along by offset tiles
int builder_uv_transform(builder_geometry* g, const builder_pick* pick, float2 scale, float turn, float2 offset) {
    builder_uv_fill(g);
    const int picked = builder_faces_pick(g, pick);
    const float across = cosf(turn * degreesToRadians), up = sinf(turn * degreesToRadians);
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            float2* uv = &g->corners[f->first + j].uv;
            const float2 at = { uv->x / (scale.x ? scale.x : 1), uv->y / (scale.y ? scale.y : 1) };
            *uv = (float2) { at.x * across + at.y * up + offset.x, at.y * across - at.x * up + offset.y };
        }
    }
    return picked;
}
