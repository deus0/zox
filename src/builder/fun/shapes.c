// Shapes to start from, each at the middle of its bottom, as a level's things are
#define builder_sides_most 64
#define builder_column_sides_most 24     // a cut through its end adds corners to it

// a face of a convex piece round a middle, turned to look out of it
static void builder_face_out(builder_geometry* g, const int* points, int count, float3 middle) {
    builder_face_add(g, 0, builder_last);
    for (int i = 0; i < count; i++) {
        builder_corner_add(g, (builder_corner) { .point = points[i] });
    }
    builder_face* f = &g->faces[g->faces_count - 1];
    if (float3_dot(builder_face_normal(g, f), float3_sub(builder_face_centre(g, f), middle)) >= 0) {
        return;
    }
    for (int i = 0; i < count; i++) {
        g->corners[f->first + i].point = points[count - 1 - i];
    }
}

static void builder_quad_out(builder_geometry* g, int a, int b, int c, int d, float3 middle) {
    const int points[] = { a, b, c, d };
    builder_face_out(g, points, 4, middle);
}

void builder_box(builder_geometry* g, float3 at, float3 size) {
    const float3 half = float3_scale(size, 0.5f), middle = { at.x, at.y + half.y, at.z };
    int p[8];
    for (int i = 0; i < 8; i++) {
        p[i] = builder_point_add(g, (float3) { middle.x + (i & 1 ? half.x : -half.x), middle.y + (i & 2 ? half.y : -half.y), middle.z + (i & 4 ? half.z : -half.z) });
    }
    builder_quad_out(g, p[0], p[2], p[6], p[4], middle);
    builder_quad_out(g, p[1], p[3], p[7], p[5], middle);
    builder_quad_out(g, p[0], p[1], p[5], p[4], middle);
    builder_quad_out(g, p[2], p[3], p[7], p[6], middle);
    builder_quad_out(g, p[0], p[1], p[3], p[2], middle);
    builder_quad_out(g, p[4], p[5], p[7], p[6], middle);
    builder_solid_add(g, middle, quaternion_identity, half);
}

// flat, looking up, cut into cells
#define builder_plane_thick 0.02f     // metres of it that are solid, under it
void builder_plane(builder_geometry* g, float3 at, float2 size, int2 cells) {
    const float3 under = { at.x, at.y - 1, at.z };
    const int first = g->points_count;
    cells = (int2) { int_max(1, cells.x), int_max(1, cells.y) };
    for (int z = 0; z <= cells.y; z++) {
        for (int x = 0; x <= cells.x; x++) {
            builder_point_add(g, (float3) { at.x + size.x * ((float) x / cells.x - 0.5f), at.y, at.z + size.y * ((float) z / cells.y - 0.5f) });
        }
    }
    for (int z = 0; z < cells.y; z++) {
        for (int x = 0; x < cells.x; x++) {
            const int p = first + z * (cells.x + 1) + x;
            builder_quad_out(g, p, p + 1, p + cells.x + 2, p + cells.x + 1, under);
        }
    }
    builder_solid_add(g, (float3) { at.x, at.y - builder_plane_thick * 0.5f, at.z }, quaternion_identity,
        (float3) { size.x * 0.5f, builder_plane_thick * 0.5f, size.y * 0.5f });
}

// a column: top is how wide its top is of its bottom, 0 a cone
void builder_cylinder(builder_geometry* g, float3 at, float3 size, int sides, float top) {
    sides = int_max(3, int_min(sides, builder_column_sides_most));
    const float3 middle = { at.x, at.y + size.y * 0.5f, at.z };
    int low[builder_face_corners], high[builder_face_corners];
    const byte pointed = top <= 0;
    const int tip = pointed ? builder_point_add(g, (float3) { at.x, at.y + size.y, at.z }) : 0;
    for (int i = 0; i < sides; i++) {
        const float turn = (i + 0.5f) * 2 * (float) M_PI / sides;
        const float x = cosf(turn) * size.x * 0.5f, z = sinf(turn) * size.z * 0.5f;
        low[i] = builder_point_add(g, (float3) { at.x + x, at.y, at.z + z });
        high[i] = pointed ? tip : builder_point_add(g, (float3) { at.x + x * top, at.y + size.y, at.z + z * top });
    }
    for (int i = 0; i < sides; i++) {
        const int next = (i + 1) % sides;
        const int points[] = { low[i], low[next], high[next], high[i] };
        builder_face_out(g, points, pointed ? 3 : 4, middle);
    }
    builder_face_out(g, low, sides, middle);
    if (!pointed) {
        builder_face_out(g, high, sides, middle);
    }
    // a box across it for every side: together they're all of it, one of straight sides
    const float inside = cosf((float) M_PI / sides), wide = sinf((float) M_PI / sides);
    const float narrow = float_max(0.25f, (1 + float_min(top, 1)) * 0.5f);
    for (int i = 0; i < sides; i++) {
        const float4 turn = quaternion_from_axis_angle(float3_up, i * 2 * (float) M_PI / sides);
        builder_solid_add(g, middle, turn, (float3) { size.x * 0.5f * inside * narrow, size.y * 0.5f, size.z * 0.5f * wide * narrow });
    }
}

// up to the north, a box a step
void builder_stairs(builder_geometry* g, float3 at, float3 size, int steps) {
    steps = int_max(1, int_min(steps, builder_sides_most));
    const float deep = size.z / steps, rise = size.y / steps, half = size.x * 0.5f;
    int ends[2][2];
    for (int i = 0; i < steps; i++) {
        const float z = at.z - size.z * 0.5f + deep * i, was = at.y + rise * i, y = was + rise;
        const float3 middle = { at.x, (at.y + y) * 0.5f, z + deep * 0.5f };
        int p[2][5];
        for (int side = 0; side < 2; side++) {
            const float x = at.x + (side ? half : -half);
            p[side][0] = i ? ends[side][0] : builder_point_add(g, (float3) { x, at.y, z });
            p[side][1] = i ? ends[side][1] : p[side][0];
            p[side][2] = builder_point_add(g, (float3) { x, y, z });
            p[side][3] = builder_point_add(g, (float3) { x, y, z + deep });
            p[side][4] = builder_point_add(g, (float3) { x, at.y, z + deep });
            const int points[] = { p[side][0], p[side][2], p[side][3], p[side][4] };
            builder_face_out(g, points, 4, middle);
            ends[side][0] = p[side][4];
            ends[side][1] = p[side][3];
        }
        builder_quad_out(g, p[0][1], p[1][1], p[1][2], p[0][2], middle);      // its riser
        builder_quad_out(g, p[0][2], p[1][2], p[1][3], p[0][3], middle);      // its tread
        builder_quad_out(g, p[0][0], p[1][0], p[1][4], p[0][4], middle);
        if (i == steps - 1) {
            builder_quad_out(g, p[0][3], p[1][3], p[1][4], p[0][4], middle);
        }
        builder_solid_add(g, middle, quaternion_identity, (float3) { half, (y - at.y) * 0.5f, deep * 0.5f });
    }
}

// a slab under a slope between two edges of a shape, what's solid of it
#define builder_slope_thick 0.1f
static void builder_slope_solid(builder_geometry* g, float3 low, float3 high, float half, float3 inside) {
    const float3 along = float3_sub(high, low), middle = float3_mid(low, high);
    const float3 way = float3_normalize(along), across = fabsf(way.x) > fabsf(way.z) ? (float3) { 0, 0, 1 } : (float3) { 1, 0, 0 };
    float3 out = float3_normalize(float3_cross(way, across));
    out = float3_dot(out, float3_sub(middle, inside)) < 0 ? float3_scale(out, -1) : out;
    const float4 rotation = quaternion_from_normal_up(way, out);
    builder_solid_add(g, float3_sub(middle, float3_scale(out, builder_slope_thick * 0.5f)), rotation,
        (float3) { half, builder_slope_thick * 0.5f, float3_length(along) * 0.5f });
}

// what's between a line of points at its south end and the same at its north: a roof, a ramp
static void builder_prism_of(builder_geometry* g, const float3* points, int count, float3 long_way) {
    int ends[2][8];
    float3 middle = float3_scale(long_way, 0.5f);
    for (int i = 0; i < count; i++) {
        ends[0][i] = builder_point_add(g, points[i]);
        ends[1][i] = builder_point_add(g, float3_add(points[i], long_way));
        middle = float3_add(middle, float3_scale(points[i], 1.0f / count));
    }
    builder_face_out(g, ends[0], count, middle);
    builder_face_out(g, ends[1], count, middle);
    for (int i = 0; i < count; i++) {
        const int next = (i + 1) % count;
        builder_quad_out(g, ends[0][i], ends[0][next], ends[1][next], ends[1][i], middle);
    }
}

// a roof, its ridge north to south
void builder_prism(builder_geometry* g, float3 at, float3 size) {
    const float half = size.x * 0.5f, z = at.z - size.z * 0.5f;
    const float3 points[] = { { at.x - half, at.y, z }, { at.x + half, at.y, z }, { at.x, at.y + size.y, z } };
    builder_prism_of(g, points, 3, (float3) { 0, 0, size.z });
    const float3 ridge = { at.x, at.y + size.y, at.z }, inside = { at.x, at.y, at.z };
    builder_slope_solid(g, (float3) { at.x - half, at.y, at.z }, ridge, size.z * 0.5f, inside);
    builder_slope_solid(g, (float3) { at.x + half, at.y, at.z }, ridge, size.z * 0.5f, inside);
}

// up to the north
void builder_ramp(builder_geometry* g, float3 at, float3 size) {
    const float x = at.x - size.x * 0.5f, half = size.z * 0.5f;
    const float3 points[] = { { x, at.y, at.z - half }, { x, at.y, at.z + half }, { x, at.y + size.y, at.z + half } };
    builder_prism_of(g, points, 3, (float3) { size.x, 0, 0 });
    builder_slope_solid(g, (float3) { at.x, at.y, at.z - half }, (float3) { at.x, at.y + size.y, at.z + half }, size.x * 0.5f, (float3) { at.x, at.y, at.z + half });
    builder_solid_add(g, (float3) { at.x, at.y + size.y * 0.5f, at.z + half - builder_slope_thick * 0.5f }, quaternion_identity,
        (float3) { size.x * 0.5f, size.y * 0.5f, builder_slope_thick * 0.5f });
}

// a piece of a ring, its 8 points inside and outside, front and back
static void builder_ring_piece(builder_geometry* g, const int p[2][2][2], byte first, byte last) {
    float3 middle = float3_zero;
    for (int i = 0; i < 8; i++) {
        middle = float3_add(middle, float3_scale(g->points[p[i >> 2][i >> 1 & 1][i & 1]], 0.125f));
    }
    // p[end][inside, outside][front, back]
    builder_quad_out(g, p[0][1][0], p[0][1][1], p[1][1][1], p[1][1][0], middle);
    builder_quad_out(g, p[0][0][0], p[0][0][1], p[1][0][1], p[1][0][0], middle);
    builder_quad_out(g, p[0][0][0], p[0][1][0], p[1][1][0], p[1][0][0], middle);
    builder_quad_out(g, p[0][0][1], p[0][1][1], p[1][1][1], p[1][0][1], middle);
    if (first) {
        builder_quad_out(g, p[0][0][0], p[0][1][0], p[0][1][1], p[0][0][1], middle);
    }
    if (last) {
        builder_quad_out(g, p[1][0][0], p[1][1][0], p[1][1][1], p[1][0][1], middle);
    }
    // a box between its ends' middles
    const float3 from = float3_mid(g->points[p[0][0][0]], g->points[p[0][1][1]]), to = float3_mid(g->points[p[1][0][0]], g->points[p[1][1][1]]);
    const float3 deep = float3_sub(g->points[p[0][0][1]], g->points[p[0][0][0]]);
    const float thick = float3_distance(g->points[p[0][0][0]], g->points[p[0][1][0]]);
    builder_solid_add(g, float3_mid(from, to), quaternion_from_normal_up(float3_sub(to, from), deep),
        (float3) { thick * 0.5f, float3_length(deep) * 0.5f, float3_distance(from, to) * 0.5f });
}

// a ring thick from its outside in: an arch to walk under (its half, up) or a pipe standing (all of it, round)
void builder_ring(builder_geometry* g, float3 at, float3 size, float thick, int sides, byte arch) {
    sides = int_max(arch ? 2 : 3, int_min(sides, builder_sides_most));
    const int ends = arch ? sides + 1 : sides;
    const float2 outside = { size.x * 0.5f, arch ? size.y : size.z * 0.5f };
    thick = float_min(thick, float_min(outside.x, outside.y) * 0.95f);
    int points[builder_sides_most + 1][2][2];
    for (int i = 0; i < ends; i++) {
        const float turn = i * (float) M_PI * (arch ? 1 : 2) / sides;
        for (int j = 0; j < 4; j++) {
            const float in = j & 2 ? 0 : thick;
            const float x = cosf(turn) * (outside.x - in), y = sinf(turn) * (outside.y - in);
            points[i][j >> 1][j & 1] = builder_point_add(g, arch ?
                (float3) { at.x + x, at.y + y, at.z + (j & 1 ? size.z : -size.z) * 0.5f } :
                (float3) { at.x + x, at.y + (j & 1 ? size.y : 0), at.z + y });
        }
    }
    for (int i = 0; i < sides; i++) {
        int piece[2][2][2];
        memcpy(piece[0], points[i], sizeof(piece[0]));
        memcpy(piece[1], points[(i + 1) % ends], sizeof(piece[1]));
        builder_ring_piece(g, (const int (*)[2][2]) piece, arch && !i, arch && i == sides - 1);
    }
}

// a face through points given in order, seen from where they go anticlockwise
void builder_face_of(builder_geometry* g, const float3* points, int count) {
    builder_face_add(g, 0, builder_last);
    for (int i = 0; i < count; i++) {
        const int point = builder_point_add(g, points[i]);
        builder_corner_add(g, (builder_corner) { .point = point });
    }
}

static float builder_turn(float2 a, float2 b, float2 c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

// whether corner i of what's left is an ear: a triangle with none of the others in it
static byte builder_is_ear(const float2* points, const int* left, int count, int i) {
    const float2 a = points[left[(i + count - 1) % count]], b = points[left[i]], c = points[left[(i + 1) % count]];
    if (builder_turn(a, b, c) <= 0) {
        return 0;
    }
    for (int j = 0; j < count; j++) {
        const float2 p = points[left[j]];
        const byte own = j == i || j == (i + 1) % count || j == (i + count - 1) % count;
        if (!own && builder_turn(a, b, p) >= 0 && builder_turn(b, c, p) >= 0 && builder_turn(c, a, p) >= 0) {
            return 0;
        }
    }
    return 1;
}

// an outline in triangles, left the order it goes round in, anticlockwise: how many, -1 if it goes over itself
static int builder_ears(const float2* outline, int* left, int count, int (*ears)[3]) {
    int made = 0;
    while (count >= 3) {
        int ear = 0;
        while (ear < count && !builder_is_ear(outline, left, count, ear)) {
            ear++;
        }
        if (ear == count) {
            return -1;
        }
        ears[made][0] = left[(ear + count - 1) % count];
        ears[made][1] = left[ear];
        ears[made++][2] = left[(ear + 1) % count];
        memmove(&left[ear], &left[ear + 1], (count - ear - 1) * sizeof(int));
        count--;
    }
    return made;
}

// a floor plan of any outline (x east, y north), in triangles looking up: 0 if it crosses itself. Extruded up it's a room's shape
byte builder_polygon(builder_geometry* g, float3 at, const float2* outline, int count) {
    float area = 0;
    int left[builder_sides_most], points[builder_sides_most], ears[builder_sides_most][3];
    count = int_min(count, builder_sides_most);
    for (int i = 0; i < count; i++) {
        area += outline[i].x * outline[(i + 1) % count].y - outline[(i + 1) % count].x * outline[i].y;
    }
    for (int i = 0; i < count; i++) {
        left[i] = area > 0 ? i : count - 1 - i;
        points[i] = builder_point_add(g, (float3) { at.x + outline[i].x, at.y, at.z + outline[i].y });
    }
    const float3 under = { at.x, at.y - 1000, at.z };
    const int triangles = builder_ears(outline, left, count, ears);
    for (int i = 0; i < triangles; i++) {
        const int triangle[] = { points[ears[i][0]], points[ears[i][1]], points[ears[i][2]] };
        builder_face_out(g, triangle, 3, under);
    }
    return triangles >= 0;
}

// an end closed: one face if nothing in its outline goes in
static void builder_sweep_end(builder_geometry* g, const float2* outline, int count, int ring, byte back) {
    int ears[builder_sides_most][3], order[builder_sides_most];
    byte round = count <= builder_face_corners;
    for (int i = 0; i < count; i++) {
        order[i] = i;
        round &= builder_turn(outline[i], outline[(i + 1) % count], outline[(i + 2) % count]) >= 0;
    }
    const int triangles = round ? 1 : int_max(0, builder_ears(outline, order, count, ears)), corners = round ? count : 3;
    for (int i = 0; i < triangles; i++) {
        builder_face_add(g, 0, builder_last);
        for (int j = 0; j < corners; j++) {
            const int k = back ? corners - 1 - j : j;
            builder_corner_add(g, (builder_corner) { .point = ring + (round ? k : ears[i][k]) });
        }
    }
}
