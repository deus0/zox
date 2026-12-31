// Round shapes and soft edges: an outline turned round, a ball, a box with its edges cut off
#define builder_round_sides_most 32      // a face's most corners, an end is one

// an outline turned round its middle, x how far out and y how high: an end that isn't on the middle is closed flat.
//  0 if there's no room in it
byte builder_revolve(builder_geometry* g, float3 at, const float2* outline, int count, int sides) {
    sides = int_max(3, int_min(sides, builder_round_sides_most));
    float turned = 0, wide = 0, low = FLT_MAX, high = -FLT_MAX;
    for (int i = 0; i < count; i++) {
        const float2 a = outline[i], b = outline[(i + 1) % count];
        turned += a.x * b.y - b.x * a.y;
        wide = float_max(wide, a.x);
        low = float_min(low, a.y);
        high = float_max(high, a.y);
        if (a.x < 0) {
            return 0;
        }
    }
    if (count < 2 || (fabsf(turned) < 1e-9f && count > 2) || wide <= 0) {
        return 0;
    }
    // from its bottom, out and up: the other way it would look in
    const byte back = count == 2 ? outline[1].y < outline[0].y : turned < 0;
    int rings[2][builder_round_sides_most];
    for (int i = 0; i < count; i++) {
        const float2 p = outline[back ? count - 1 - i : i];
        int* ring = rings[i % 2], *was = rings[(i + 1) % 2];
        const byte pole = p.x < 1e-5f;
        for (int j = 0; j < sides; j++) {
            const float turn = (j + 0.5f) * 2 * (float) M_PI / sides;
            ring[j] = pole && j ? ring[0] : builder_point_add(g, (float3) { at.x + cosf(turn) * p.x, at.y + p.y, at.z + sinf(turn) * p.x });
        }
        for (int j = 0; i && j < sides; j++) {
            const int next = (j + 1) % sides, around[4] = { was[next], was[j], ring[j], ring[next] };
            int points[4], corners = 0;
            for (int k = 0; k < 4; k++) {
                if (around[k] != around[(k + 1) % 4]) {
                    points[corners++] = around[k];
                }
            }
            if (corners > 2) {
                builder_face_add(g, 0, builder_last);
                for (int k = 0; k < corners; k++) {
                    builder_corner_add(g, (builder_corner) { .point = points[k] });
                }
            }
        }
        if ((!i || i == count - 1) && !pole) {
            builder_face_add(g, 0, builder_last);
            for (int j = 0; j < sides; j++) {
                builder_corner_add(g, (builder_corner) { .point = ring[i ? sides - 1 - j : j] });
            }
        }
    }
    const float half = wide * 0.8f;     // a box in its widest, near enough to stand on
    builder_solid_add(g, (float3) { at.x, at.y + (low + high) * 0.5f, at.z }, quaternion_identity, (float3) { half, (high - low) * 0.5f, half });
    return 1;
}

// an outline, x how far out and y how high, taken round a middle: a kerb, a collar, a gauge. turn: degrees of it from from, 0 east and 90 north, 360 all round.
//  0 if there's no room in it
byte builder_round_ring(builder_geometry* g, float3 at, const float2* outline, int count, int sides, float from, float turn) {
    float area = 0;
    float2 low = { FLT_MAX, FLT_MAX }, high = { -FLT_MAX, -FLT_MAX }, points[builder_sides_most];
    for (int i = 0; i < count; i++) {
        const float2 a = outline[i], b = outline[(i + 1) % count];
        area += a.x * b.y - b.x * a.y;
        low = (float2) { float_min(low.x, a.x), float_min(low.y, a.y) };
        high = (float2) { float_max(high.x, a.x), float_max(high.y, a.y) };
    }
    if (count < 3 || count > builder_sides_most || fabsf(area) < 1e-9f || low.x <= 0 || turn <= 0) {
        return 0;
    }
    sides = int_max(turn >= 360 ? 3 : 1, int_min(sides, 128));
    turn = float_min(360, turn);
    const byte all = turn >= 360;
    const int first = g->points_count, rings = sides + !all;
    for (int i = 0; i < count; i++) {
        points[i] = outline[area > 0 ? i : count - 1 - i];
    }
    for (int i = 0; i < rings; i++) {       // all round a side of it looks east, as a cylinder's
        const float way = (from + turn * (i + (all ? 0.5f : 0)) / sides) * degreesToRadians;
        for (int j = 0; j < count; j++) {
            builder_point_add(g, (float3) { at.x + cosf(way) * points[j].x, at.y + points[j].y, at.z + sinf(way) * points[j].x });
        }
    }
    for (int i = 0; i < sides; i++) {
        const int was = first + i * count, ring = first + (i + 1) % rings * count;
        const float middle = (from + turn * (i + (all ? 1 : 0.5f)) / sides) * degreesToRadians, half = turn / sides * 0.5f * degreesToRadians;
        for (int j = 0; j < count; j++) {
            const int next = (j + 1) % count, around[4] = { was + j, was + next, ring + next, ring + j };
            builder_face_add(g, 0, builder_last);
            for (int k = 0; k < 4; k++) {
                builder_corner_add(g, (builder_corner) { .point = around[k] });
            }
        }
        const float out = (low.x + high.x) * 0.5f * cosf(half);
        builder_solid_add(g, (float3) { at.x + cosf(middle) * out, at.y + (low.y + high.y) * 0.5f, at.z + sinf(middle) * out },
            quaternion_from_axis_angle(float3_up, -middle), (float3) { (high.x - low.x) * 0.5f, (high.y - low.y) * 0.5f, out * sinf(half) });
    }
    if (!all) {
        builder_sweep_end(g, points, count, first, 1);
        builder_sweep_end(g, points, count, first + sides * count, 0);
    }
    return 1;
}

// a ball in size, its rings half its sides
void builder_ball(builder_geometry* g, float3 at, float3 size, int sides) {
    float2 outline[builder_round_sides_most / 2 + 1];
    sides = int_max(4, int_min(sides, builder_round_sides_most));
    const int rings = sides / 2, first = g->points_count;
    for (int i = 0; i <= rings; i++) {
        const float turn = (float) M_PI * i / rings;
        outline[i] = (float2) { i && i < rings ? sinf(turn) * 0.5f : 0, 0.5f - cosf(turn) * 0.5f };
    }
    builder_revolve(g, float3_zero, outline, rings + 1, sides);
    for (int i = first; i < g->points_count; i++) {
        g->points[i] = float3_add(at, float3_multiply(g->points[i], size));
    }
    g->solids[g->solids_count - 1] = (builder_solid) { obb_new((float3) { at.x, at.y + size.y * 0.5f, at.z }, quaternion_identity, float3_scale(size, 0.4f)), quaternion_identity };
}

// a box with its edges cut off, bevel metres of each side of them
void builder_box_bevelled(builder_geometry* g, float3 at, float3 size, float bevel) {
    const float half[3] = { size.x * 0.5f, size.y * 0.5f, size.z * 0.5f };
    bevel = float_min(bevel, float_min(half[0], float_min(half[1], half[2])) * 0.98f);
    if (bevel <= 0) {
        builder_box(g, at, size);
        return;
    }
    const float3 middle = { at.x, at.y + half[1], at.z };
    int p[3][8];     // a corner's three points, one on each of its sides, whole out along its axis
    for (int axis = 0; axis < 3; axis++) {
        for (int i = 0; i < 8; i++) {
            float point[3];
            for (int j = 0; j < 3; j++) {
                point[j] = (i >> j & 1 ? 1 : -1) * (half[j] - (j == axis ? 0 : bevel));
            }
            p[axis][i] = builder_point_add(g, float3_add(middle, (float3) { point[0], point[1], point[2] }));
        }
    }
    for (int axis = 0; axis < 3; axis++) {
        const int b = 1 << (axis + 1) % 3, c = 1 << (axis + 2) % 3, a = 1 << axis;
        for (int side = 0; side < 2; side++) {
            const int s = side ? a : 0;
            builder_quad_out(g, p[axis][s], p[axis][s | b], p[axis][s | b | c], p[axis][s | c], middle);
        }
        for (int edge = 0; edge < 4; edge++) {      // those along axis, between the other two's sides
            const int s = (edge & 1 ? b : 0) | (edge & 2 ? c : 0), on_b = (axis + 1) % 3, on_c = (axis + 2) % 3;
            builder_quad_out(g, p[on_b][s], p[on_b][s | a], p[on_c][s | a], p[on_c][s], middle);
        }
    }
    for (int i = 0; i < 8; i++) {
        const int points[] = { p[0][i], p[1][i], p[2][i] };
        builder_face_out(g, points, 3, middle);
    }
    builder_solid_add(g, middle, quaternion_identity, (float3) { half[0], half[1], half[2] });
}
