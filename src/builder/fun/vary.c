// Copies strewn on a shape, and its pieces made each a little of its own: by a seed, the same for one
// from 0 to 1, a seed's which'th
static float builder_roll(uint seed, int which, int part) {
    return (position_seed(seed, (int3) { which, part, 0x51ED }) % 65536) / 65535.0f;
}

// three, each from -1 to 1
static float3 builder_roll_way(uint seed, int which, int part) {
    return (float3) { builder_roll(seed, which, part) * 2 - 1, builder_roll(seed, which, part + 1) * 2 - 1, builder_roll(seed, which, part + 2) * 2 - 1 };
}

// the first point of the piece a point is in, of: a point nearer it each
static int builder_piece_root(int* of, int point) {
    while (of[point] != point) {
        of[point] = of[of[point]];
        point = of[point];
    }
    return point;
}

// each face's piece: faces that share a point are of one. How many, the caller frees them
static int* builder_pieces(const builder_geometry* g, int* count) {
    int* of = zox_malloc((g->points_count + 1) * sizeof(int));
    int* pieces = zox_malloc((g->faces_count + 1) * sizeof(int));
    int* named = zox_malloc((g->points_count + 1) * sizeof(int));
    for (int i = 0; i < g->points_count; i++) {
        of[i] = i;
        named[i] = -1;
    }
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        for (int j = 1; j < f->count; j++) {
            const int a = builder_piece_root(of, g->corners[f->first].point), b = builder_piece_root(of, g->corners[f->first + j].point);
            of[int_max(a, b)] = int_min(a, b);
        }
    }
    *count = 0;
    for (int i = 0; i < g->faces_count; i++) {
        const int a = builder_piece_root(of, g->corners[g->faces[i].first].point);
        named[a] = named[a] < 0 ? (*count)++ : named[a];
        pieces[i] = named[a];
    }
    zox_free(of);
    zox_free(named);
    return pieces;
}

// each of its pieces moved, turned about its own middle and made bigger or smaller, by as much as move, turn (degrees) and size at most.
//  What's solid stays with the piece it's in the middle of
int builder_jitter(builder_geometry* g, float3 move, float3 turn, float size, uint seed) {
    int count;
    builder_points_weld(g);
    int* pieces = builder_pieces(g, &count);
    float3* low = zox_malloc((count + 1) * sizeof(float3)), *high = zox_malloc((count + 1) * sizeof(float3));
    int* point_pieces = builder_new(g->points_count, sizeof(int));
    builder_place* places = zox_malloc((count + 1) * sizeof(builder_place));
    for (int i = 0; i < count; i++) {
        low[i] = float3_single(FLT_MAX);
        high[i] = float3_single(-FLT_MAX);
    }
    for (int i = 0; i < g->faces_count; i++) {
        for (int j = 0; j < g->faces[i].count; j++) {
            const int point = g->corners[g->faces[i].first + j].point, piece = pieces[i];
            point_pieces[point] = piece;
            low[piece] = float3_min(low[piece], g->points[point]);
            high[piece] = float3_max(high[piece], g->points[point]);
        }
    }
    for (int i = 0; i < count; i++) {
        const float3 middle = float3_mid(low[i], high[i]);
        const float4 rotation = builder_rotation(float3_multiply(turn, builder_roll_way(seed, i, 3)));
        const float3 scale = float3_single(float_max(0.01f, 1 + size * builder_roll_way(seed, i, 6).x));
        const float3 to = float3_add(middle, float3_multiply(move, builder_roll_way(seed, i, 0)));
        places[i] = (builder_place) { float3_sub(to, float4_rotate_float3(rotation, float3_multiply(middle, scale))), rotation, scale };
    }
    for (int i = 0; i < g->solids_count; i++) {
        int in = -1;
        float nearest = FLT_MAX;
        for (int j = 0; j < count; j++) {
            const float distance = float3_distance(float3_mid(low[j], high[j]), g->solids[i].box.centre);
            in = distance < nearest ? j : in;
            nearest = float_min(nearest, distance);
        }
        g->solids[i] = in < 0 ? g->solids[i] : builder_solid_place(&places[in], &g->solids[i]);
    }
    for (int i = 0; i < g->faces_count; i++) {
        for (int j = 0; j < g->faces[i].count; j++) {
            builder_corner* corner = &g->corners[g->faces[i].first + j];
            corner->normal = float4_rotate_float3(places[pieces[i]].rotation, corner->normal);
        }
    }
    for (int i = 0; i < g->points_count; i++) {
        g->points[i] = builder_place_point(&places[point_pieces[i]], g->points[i]);
    }
    zox_free(pieces);
    zox_free(low);
    zox_free(high);
    zox_free(point_pieces);
    zox_free(places);
    return count;
}

typedef struct {
    int count;
    uint seed;
    float2 size;                        // of a copy, from and to
    float apart;                        // metres between two at least
    byte upright;                       // up whatever the face, else out of it
} builder_strewn;

// copies of one on the picked faces of onto, each turned its own way about its up: how many had room
#define builder_strew_tries 12
int builder_scatter(builder_geometry* g, const builder_geometry* one, builder_geometry* onto, const builder_pick* pick, const builder_strewn* s) {
    float whole = 0;
    builder_faces_pick(onto, pick);
    for (int i = 0; i < onto->faces_count; i++) {
        whole += onto->faces[i].flags & builder_picked ? float3_length(builder_face_area(onto, &onto->faces[i])) : 0;
    }
    float3* taken = zox_malloc((s->count + 1) * sizeof(float3));
    int made = 0;
    for (int i = 0; whole > 0 && i < s->count * builder_strew_tries && made < s->count; i++) {
        float at = builder_roll(s->seed, i, 0) * whole;
        int face = -1, triangle = 1;
        float3 across = float3_zero, up = float3_zero, from = float3_zero;
        // the triangle that far through all there are, a larger one as much likelier
        for (int j = 0; j < onto->faces_count && at >= 0; j++) {
            const builder_face* f = &onto->faces[j];
            for (triangle = 1; f->flags & builder_picked && triangle + 1 < f->count && at >= 0; triangle++) {
                from = builder_corner_at(onto, f, 0);
                across = float3_sub(builder_corner_at(onto, f, triangle), from);
                up = float3_sub(builder_corner_at(onto, f, triangle + 1), from);
                at -= float3_length(float3_cross(across, up));
                face = j;
            }
        }
        float u = builder_roll(s->seed, i, 1), v = builder_roll(s->seed, i, 2);
        if (u + v > 1) {
            u = 1 - u;
            v = 1 - v;
        }
        const float3 place = float3_add(from, float3_add(float3_scale(across, u), float3_scale(up, v)));
        byte room = face >= 0;
        for (int j = 0; j < made && room; j++) {
            room = float3_distance(taken[j], place) >= s->apart;
        }
        if (room) {
            const float4 stands = s->upright ? quaternion_identity : quaternion_from_to(float3_up, builder_face_normal(onto, &onto->faces[face]));
            const float size = s->size.x + (s->size.y - s->size.x) * builder_roll(s->seed, i, 3);
            const builder_place in = { place, quaternion_rotate(stands, builder_rotation((float3) { 0, 360 * builder_roll(s->seed, i, 4), 0 })), float3_single(size) };
            builder_geometry_add_at(g, one, &in);
            taken[made++] = place;
        }
    }
    zox_free(taken);
    return made;
}

// the corners of the picked faces of a colour, from it to another along an axis: over their material's, that's as it was where they're white
void builder_paint(builder_geometry* g, const builder_pick* pick, float3 from, float3 to, byte axis) {
    const float3 along = { axis == 0, axis == 1, axis == 2 };
    float low = FLT_MAX, high = -FLT_MAX;
    builder_faces_pick(g, pick);
    for (int turn = 0; turn < 2; turn++) {
        for (int i = 0; i < g->faces_count; i++) {
            const builder_face* f = &g->faces[i];
            for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
                const float at = float3_dot(builder_corner_at(g, f, j), along);
                if (turn) {
                    g->corners[f->first + j].fade = float3_sub(float3_one, float3_lerp(from, to, (at - low) / float_max(1e-6f, high - low)));
                } else {
                    low = float_min(low, at);
                    high = float_max(high, at);
                }
            }
        }
    }
}

// each picked face, or each piece of it, up to amount darker: planks, bricks and books aren't all one shade
void builder_vary(builder_geometry* g, const builder_pick* pick, float amount, uint seed, byte faces) {
    int count = 0;
    int* pieces = faces ? NULL : builder_pieces(g, &count);
    builder_faces_pick(g, pick);
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        const float keeps = 1 - float_max(0, float_min(1, amount)) * builder_roll(seed, faces ? i : pieces[i], 7);
        for (int j = 0; f->flags & builder_picked && j < f->count; j++) {
            float3* fade = &g->corners[f->first + j].fade;
            *fade = float3_sub(float3_one, float3_scale(float3_sub(float3_one, *fade), keeps));
        }
    }
    zox_free(pieces);
}
