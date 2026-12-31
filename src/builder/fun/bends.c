// A line's corners made round: an outline's with round=, a path's with bend=
#define builder_bend_steps 4            // to a corner, however sharp: so an outline and the one it turns into still have as many

// points left where a line goes round its corners, reach metres round each (less where two are too close), into out: how many
static int builder_line_bent(const float3* points, int count, byte loop, float reach, float3* out, int most) {
    int made = 0;
    for (int i = 0; i < count; i++) {
        const float3 at = points[i], before = points[(i + count - 1) % count], after = points[(i + 1) % count];
        const float3 in = float3_sub(at, before), on = float3_sub(after, at);
        const float in_long = float3_length(in), on_long = float3_length(on);
        const byte end = !loop && (!i || i == count - 1);
        const float turn = end || in_long < 1e-5f || on_long < 1e-5f ? 0 : acosf(float_max(-1, float_min(1, float3_dot(in, on) / (in_long * on_long))));
        if (reach <= 0 || turn < 0.01f || turn > 3.1f || made + builder_bend_steps + count - i > most) {
            out[made++] = at;
            continue;
        }
        const float off = float_min(reach * tanf(turn * 0.5f), float_min(in_long, on_long) * 0.49f), round = off / tanf(turn * 0.5f);
        const float3 from = float3_sub(at, float3_scale(in, off / in_long)), way = float3_scale(in, 1 / in_long);
        const float3 side = float3_normalize(float3_sub(on, float3_scale(way, float3_dot(on, way))));
        for (int j = 0; j <= builder_bend_steps; j++) {
            const float a = turn * j / builder_bend_steps;
            out[made++] = float3_add(from, float3_add(float3_scale(way, sinf(a) * round), float3_scale(side, (1 - cosf(a)) * round)));
        }
    }
    return made;
}

// an outline's, in place
static int builder_outline_rounded(float2* outline, int count, float reach) {
    float3 flat[builder_sides_most], bent[builder_sides_most];
    if (reach <= 0 || count < 3 || count > builder_sides_most) {
        return count;
    }
    for (int i = 0; i < count; i++) {
        flat[i] = (float3) { outline[i].x, outline[i].y, 0 };
    }
    const int made = builder_line_bent(flat, count, 1, reach, bent, builder_sides_most);
    for (int i = 0; i < made; i++) {
        outline[i] = (float2) { bent[i].x, bent[i].y };
    }
    return made;
}
