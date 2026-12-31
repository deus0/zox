// An outline taken along a path: a tube, a moulding, a gutter, a horn; and copies of a shape along one: posts, beads, a track's ties
#define builder_path_steps_most 16

// a place on a path: y up and z on along it, x what's left
typedef struct {
    float3 at, way, side;
    float3 bend;                        // out of a corner's bend, 0,0,0 on a straight
    float wider;                        // that way, so an outline's sides stay as far apart
    float along;                        // metres from its start
} builder_frame;

// a path's points, each once: more than one, none on the one before it
static byte builder_path_is(const float3* points, int count, byte loop) {
    for (int i = 1; i < count + loop; i++) {
        if (float3_distance(points[i - 1], points[i % count]) < 1e-5f) {
            return 0;
        }
    }
    return count >= 2 + loop;
}

// one past its ends is its end, or of a loop goes on round it
static float3 builder_path_point(const float3* points, int count, byte loop, int i) {
    return points[loop ? (i + count) % count : int_max(0, int_min(count - 1, i))];
}

// where a line through points is, along from a to the next: through each, no corner at it. Of a loop the last's next is the first
static float3 builder_curve(const float3* points, int count, byte loop, int a, float along) {
    const float3 p0 = builder_path_point(points, count, loop, a - 1), p1 = builder_path_point(points, count, loop, a);
    const float3 p2 = builder_path_point(points, count, loop, a + 1), p3 = builder_path_point(points, count, loop, a + 2);
    const float t = along, t2 = t * t, t3 = t2 * t;
    const float w0 = -t3 + 2 * t2 - t, w1 = 3 * t3 - 5 * t2 + 2, w2 = -3 * t3 + 4 * t2 + t, w3 = t3 - t2;
    return float3_scale(float3_add(float3_add(float3_scale(p0, w0), float3_scale(p1, w1)), float3_add(float3_scale(p2, w2), float3_scale(p3, w3))), 0.5f);
}

// what's along a path, steps places between two points: over 1 it bends through them. Of a loop the last is the first again. NULL if it's no path
static builder_frame* builder_path_frames(const float3* points, int count, byte loop, int steps, int* made) {
    if (!builder_path_is(points, count, loop)) {
        return NULL;
    }
    steps = int_max(1, int_min(steps, builder_path_steps_most));
    const int frames_count = (count - !loop) * steps + 1;
    builder_frame* frames = builder_new(frames_count, sizeof(builder_frame));
    for (int i = 0; i < frames_count; i++) {
        const int a = int_min(count - 1 - !loop, i / steps);
        frames[i].at = steps == 1 ? points[i % count] : builder_curve(points, count, loop, a, (float) (i - a * steps) / steps);
        frames[i].along = i ? frames[i - 1].along + float3_distance(frames[i].at, frames[i - 1].at) : 0;
    }
    for (int i = 0; i < frames_count; i++) {
        builder_frame* f = &frames[i];
        const byte first = !i, last = i == frames_count - 1;
        const float3 before = frames[first ? (loop ? frames_count - 2 : 0) : i - 1].at, next = frames[last ? (loop ? 1 : i) : i + 1].at;
        const float3 in = first && !loop ? float3_zero : float3_normalize(float3_sub(f->at, before));
        const float3 out = last && !loop ? float3_zero : float3_normalize(float3_sub(next, f->at));
        f->way = float3_normalize(float3_add(in, out));
        // from its start a side level with the ground, east when it goes north or up, then turned only as the path turns
        const float3 up = fabsf(f->way.y) < 0.9f ? float3_up : (float3) { 0, 0, f->way.y > 0 ? -1 : 1 };
        f->side = first ? float3_normalize(float3_cross(up, f->way)) : float4_rotate_float3(quaternion_from_to(frames[i - 1].way, f->way), frames[i - 1].side);
        const float turned = (first || last) && !loop ? 1 : float3_dot(in, f->way);
        f->bend = turned < 0.999f ? float3_normalize(float3_sub(in, out)) : float3_zero;
        f->wider = 1 / float_max(0.4f, turned) - 1;
    }
    // a loop's end meets its start: what it turned on the way is given back along it
    const builder_frame* start = &frames[0], *end = &frames[frames_count - 1];
    const float off = loop ? atan2f(float3_dot(float3_cross(end->side, start->side), start->way), float3_dot(end->side, start->side)) : 0;
    for (int i = 1; loop && i < frames_count; i++) {
        frames[i].side = float4_rotate_float3(quaternion_from_axis_angle(frames[i].way, off * i / (frames_count - 1)), frames[i].side);
    }
    *made = frames_count;
    return frames;
}

typedef struct {
    float3 at;
    const float2* outline;              // x to its side, y up: as it's seen going north, x east
    const float3* path;
    int outline_count, path_count, steps;
    float end;                          // its size at its end, 1 as at its start, 0 a point
    float twist;                        // degrees it's turned by there
    float solid;                        // how much of its box is solid
    byte loop;
    const float2* sizes;                // how wide and high it is at each point of its path, NULL as it's drawn
    const float2* to;                   // the outline it is by its end, corner for corner, NULL the same
} builder_swept;

// how wide and high it is part of its way, a step after one of its path's points
static float2 builder_swept_size(const builder_swept* s, int step, int steps, float part) {
    const float end = 1 + (float_max(0, s->end) - 1) * part;
    if (!s->sizes) {
        return float2_single(end);
    }
    float3 sizes[builder_sides_most];
    for (int i = 0; i < s->path_count; i++) {
        sizes[i] = (float3) { s->sizes[i].x, s->sizes[i].y, 0 };
    }
    const int a = int_min(s->path_count - 1 - !s->loop, step / steps);
    const float along = (float) (step - a * steps) / steps;
    const float3 from = sizes[a], next = sizes[(a + 1) % s->path_count];
    const float3 size = steps == 1 ? (along > 0 ? next : from) : builder_curve(sizes, s->path_count, s->loop, a, along);
    return (float2) { float_max(0, size.x) * end, float_max(0, size.y) * end };
}

// 0 if its path isn't one, or its outline goes over itself. A texture goes round it and along it, a metre a metre
byte builder_sweep(builder_geometry* g, const builder_swept* s) {
    float2 outline[builder_sides_most], to[builder_sides_most];
    float round[builder_sides_most + 1] = { 0 }, area = 0;
    const int count = s->outline_count;
    int rings = 0, ears[builder_sides_most][3], order[builder_sides_most];
    if (count < 3 || count > builder_sides_most || (s->sizes && s->path_count > builder_sides_most)) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        area += s->outline[i].x * s->outline[(i + 1) % count].y - s->outline[(i + 1) % count].x * s->outline[i].y;
    }
    float2 low = { FLT_MAX, FLT_MAX }, high = { -FLT_MAX, -FLT_MAX };
    for (int i = 0; i < count; i++) {
        outline[i] = s->outline[area > 0 ? i : count - 1 - i];
        to[i] = s->to ? s->to[area > 0 ? i : count - 1 - i] : outline[i];
        order[i] = i;
        round[i + 1] = round[i] + float2_distance(outline[i], s->outline[area > 0 ? (i + 1) % count : (2 * count - 2 - i) % count]);
        low = (float2) { float_min(low.x, outline[i].x), float_min(low.y, outline[i].y) };
        high = (float2) { float_max(high.x, outline[i].x), float_max(high.y, outline[i].y) };
    }
    builder_frame* frames = builder_ears(outline, order, count, ears) < 0 ? NULL : builder_path_frames(s->path, s->path_count, s->loop, s->steps, &rings);
    if (!frames) {
        return 0;
    }
    const int first = g->points_count, steps = (rings - 1) / (s->path_count - !s->loop);
    const float length = frames[rings - 1].along;
    byte points = 0, first_point = 0, was_point = 0;
    for (int i = 0; i < rings; i++) {
        const builder_frame* f = &frames[i];
        const float part = f->along / length, turn = s->twist * degreesToRadians * part;
        const float2 size = builder_swept_size(s, i, steps, part);
        const float3 up = float3_cross(f->way, f->side);
        const byte point = float_max(size.x, size.y) < 1e-4f, closes = s->loop && i == rings - 1;
        const int ring = closes ? first : g->points_count, was = first + (i - 1) * count;
        for (int j = 0; j < count && !closes; j++) {
            const float2 o = { (outline[j].x + (to[j].x - outline[j].x) * part) * size.x, (outline[j].y + (to[j].y - outline[j].y) * part) * size.y };
            const float2 p = { o.x * cosf(turn) - o.y * sinf(turn), o.x * sinf(turn) + o.y * cosf(turn) };
            float3 reach = float3_add(float3_scale(f->side, p.x), float3_scale(up, p.y));
            reach = float3_add(reach, float3_scale(f->bend, float3_dot(reach, f->bend) * f->wider));
            builder_point_add(g, float3_add(s->at, float3_add(f->at, reach)));
        }
        for (int j = 0; i && j < count; j++) {
            const int next = (j + 1) % count, around[4] = { was + j, was + next, ring + next, ring + j };
            const float2 uvs[4] = { { round[j], frames[i - 1].along }, { round[j + 1], frames[i - 1].along }, { round[j + 1], f->along }, { round[j], f->along } };
            builder_face_add(g, 0, builder_last | builder_mapped);
            for (int k = 0; k < 4; k++) {       // to a point or from one: a corner less
                if (!(point && k == 3) && !(was_point && k == 1)) {
                    builder_corner_add(g, (builder_corner) { .point = around[k], .uv = uvs[k] });
                }
            }
        }
        points |= point;
        first_point = i ? first_point : point;
        was_point = point;
        if (i && i % steps == 0) {      // what's solid: a box from one of its points to the next
            const builder_frame* from = &frames[i - steps];
            const float3 whole = float3_sub(f->at, from->at), way = float3_normalize(whole);
            const float2 wide = builder_swept_size(s, i - steps / 2 - (steps == 1), steps, (from->along + f->along) * 0.5f / length);
            const float3 side = float3_normalize(float3_sub(from->side, float3_scale(way, float3_dot(from->side, way)))), over = float3_cross(way, side);
            const float3 off = float3_add(float3_scale(side, (low.x + high.x) * 0.5f * wide.x), float3_scale(over, (low.y + high.y) * 0.5f * wide.y));
            builder_solid_add(g, float3_add(float3_add(s->at, off), float3_mid(f->at, from->at)), quaternion_from_normal_up(way, over),
                (float3) { (high.x - low.x) * 0.5f * wide.x * s->solid, (high.y - low.y) * 0.5f * wide.y * s->solid, float3_length(whole) * 0.5f });
        }
    }
    if (!s->loop) {
        if (!first_point) {
            builder_sweep_end(g, outline, count, first, 1);
        }
        if (!was_point) {
            builder_sweep_end(g, to, count, g->points_count - count, 0);
        }
    }
    zox_free(frames);
    if (points) {
        builder_points_weld(g);     // a ring of it is a point
    }
    return 1;
}

// a round tube thick metres across along points, its ends closed. end: how thick it is there, 1 as at its start
byte builder_tube(builder_geometry* g, float3 at, const float3* points, int count, float thick, int sides, int steps, float end, byte loop) {
    float2 outline[builder_round_sides_most];
    sides = int_max(3, int_min(sides, builder_round_sides_most));
    for (int i = 0; i < sides; i++) {
        const float turn = i * 2 * (float) M_PI / sides;
        outline[i] = (float2) { cosf(turn) * thick * 0.5f, sinf(turn) * thick * 0.5f };
    }
    const builder_swept swept = { at, outline, points, sides, count, steps, end, 0, 0.8f, loop, NULL, NULL };
    return thick > 0 && builder_sweep(g, &swept);
}

// a spring standing in size: a round wire thick metres across, turned about its middle so many times from its bottom to its top
#define builder_coil_steps 16           // to a turn
#define builder_coil_turns 64
byte builder_coil(builder_geometry* g, float3 at, float3 size, float turns, float thick, int sides) {
    const int count = turns > 0 && turns <= builder_coil_turns ? (int) ceilf(turns * builder_coil_steps) + 1 : 0;
    if (count < 2 || thick <= 0 || thick >= float_min(size.x, size.z) || thick >= size.y) {
        return 0;
    }
    float3* points = builder_new(count, sizeof(float3));
    for (int i = 0; i < count; i++) {
        const float part = (float) i / (count - 1), turn = part * turns * 2 * (float) M_PI;
        points[i] = (float3) { cosf(turn) * (size.x - thick) * 0.5f, thick * 0.5f + (size.y - thick) * part, sinf(turn) * (size.z - thick) * 0.5f };
    }
    const int solids = g->solids_count;
    const byte made = builder_tube(g, at, points, count, thick, sides, 1, 1, 0);
    g->solids_count = solids;           // a box round it, not one a step
    builder_solid_add(g, (float3) { at.x, at.y + size.y * 0.5f, at.z }, quaternion_identity, float3_scale(size, 0.45f));
    zox_free(points);
    return made;
}

// a copy of what's in one, placed, added to g
void builder_geometry_add_at(builder_geometry* g, const builder_geometry* one, const builder_place* at) {
    const int points = g->points_count, corners = g->corners_count, solids = g->solids_count;
    const float3 scale = at->scale;
    builder_geometry_add(g, one);
    for (int i = points; i < g->points_count; i++) {
        g->points[i] = builder_place_point(at, g->points[i]);
    }
    for (int i = corners; i < g->corners_count; i++) {
        const float3 normal = g->corners[i].normal;
        g->corners[i].normal = float4_rotate_float3(at->rotation, float3_normalize((float3) { normal.x * scale.y * scale.z, normal.y * scale.x * scale.z, normal.z * scale.x * scale.y }));
    }
    for (int i = solids; i < g->solids_count; i++) {
        g->solids[i] = builder_solid_place(at, &g->solids[i]);
    }
}

#define builder_repeat_most 1024
// count of it, each moved, turned and scaled by place from the one before: a row, a ring, a winding stair. 0 of them: nothing
void builder_repeat(builder_geometry* g, int count, const builder_place* place) {
    builder_geometry one = *g;
    builder_place at = builder_place_none;
    *g = (builder_geometry) { 0 };
    for (int i = 0; i < count; i++) {
        builder_geometry_add_at(g, &one, &at);
        at = builder_place_in(&at, place);
    }
    builder_geometry_free(&one);
}

// count of it as far apart along a path, its north on along it: from its start to its end, or all round a loop. upright: only turned about y.
//  0 if its path isn't one
byte builder_follow(builder_geometry* g, const float3* path, int path_count, int steps, int count, byte loop, byte upright) {
    int frames_count = 0;
    builder_frame* frames = builder_path_frames(path, path_count, loop, steps, &frames_count);
    if (!frames) {
        return 0;
    }
    builder_geometry one = *g;
    *g = (builder_geometry) { 0 };
    for (int i = 0, a = 0; i < count; i++) {
        const float along = frames[frames_count - 1].along * i / float_max(1, count - !loop);
        while (a < frames_count - 2 && frames[a + 1].along < along) {
            a++;
        }
        const builder_frame* from = &frames[a], *to = &frames[a + 1];
        const float part = float_max(0, float_min(1, (along - from->along) / float_max(1e-6f, to->along - from->along)));
        const byte straight = steps <= 1;       // between two points of a path that doesn't bend it's along that part, at one half to each
        float3 way = straight && part > 0.001f && part < 0.999f ? float3_normalize(float3_sub(to->at, from->at)) : float3_normalize(float3_lerp(from->way, to->way, part));
        float3 side = float3_lerp(from->side, to->side, part);
        way = upright && fabsf(way.y) < 0.999f ? float3_normalize((float3) { way.x, 0, way.z }) : way;
        side = float3_normalize(float3_sub(side, float3_scale(way, float3_dot(side, way))));
        const float3 up = upright && fabsf(way.y) < 0.999f ? float3_up : float3_cross(way, side);
        const builder_place at = { float3_lerp(from->at, to->at, part), quaternion_from_normal_up(way, up), float3_one };
        builder_geometry_add_at(g, &one, &at);
    }
    builder_geometry_free(&one);
    zox_free(frames);
    return 1;
}
