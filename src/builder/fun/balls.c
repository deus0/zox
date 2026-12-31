// A geometry's faces in balls in balls, so what touches a place or a line is found without asking all of them (light.c, overlaps.c)

// some of its faces, in a ball round them: what doesn't touch it touches none of them. Half of them are in the next one, half in the one after that and
//  all in it, down to a few
#define builder_balls_few 4
typedef struct {
    float3 centre;
    float size;
    int first, count;               // its faces, in the order of builder_balls' (count 0: they're in the two in it)
    int past;                       // the first that isn't in it
} builder_ball_of;

typedef struct {
    const builder_geometry* g;
    float3* normals;
    float3* centres;
    float* sizes;                   // metres from a face's centre to its furthest corner
    int* order;                     // faces, those close to each other together
    builder_ball_of* balls;
    int count;
} builder_balls;

static float builder_balls_axis(float3 at, int axis) {
    return axis == 0 ? at.x : axis == 1 ? at.y : at.z;
}

// count faces from first in the order in a ball, then each half of them
static void builder_balls_part(builder_balls* all, int first, int count) {
    const int ball = all->count++;
    float3 low = float3_single(FLT_MAX), high = float3_single(-FLT_MAX);
    float size = 0;
    for (int i = first; i < first + count; i++) {
        low = float3_min(low, all->centres[all->order[i]]);
        high = float3_max(high, all->centres[all->order[i]]);
    }
    const float3 centre = float3_mid(low, high), wide = float3_sub(high, low);
    for (int i = first; i < first + count; i++) {
        size = float_max(size, float3_distance(centre, all->centres[all->order[i]]) + all->sizes[all->order[i]]);
    }
    const byte few = count <= builder_balls_few;
    if (!few) {
        const int axis = wide.x >= wide.y && wide.x >= wide.z ? 0 : wide.y >= wide.z ? 1 : 2;
        const float middle = builder_balls_axis(centre, axis);
        int half = first;
        for (int i = first; i < first + count; i++) {
            const int face = all->order[i];
            if (builder_balls_axis(all->centres[face], axis) < middle) {
                all->order[i] = all->order[half];
                all->order[half++] = face;
            }
        }
        half = half == first || half == first + count ? first + count / 2 : half;      // all in one place
        builder_balls_part(all, first, half - first);
        builder_balls_part(all, half, first + count - half);
    }
    all->balls[ball] = (builder_ball_of) { centre, size, first, few ? count : 0, all->count };
}

// the caller frees it: builder_balls_free
static builder_balls builder_balls_of(const builder_geometry* g) {
    const int count = g->faces_count;
    builder_balls all = { g, builder_new(count, sizeof(float3)), builder_new(count, sizeof(float3)), builder_new(count, sizeof(float)), builder_new(count, sizeof(int)),
        builder_new(count * 2 + 1, sizeof(builder_ball_of)), 0 };
    for (int i = 0; i < count; i++) {
        const builder_face* f = &g->faces[i];
        all.normals[i] = builder_face_normal(g, f);
        all.centres[i] = builder_face_centre(g, f);
        for (int j = 0; j < f->count; j++) {
            all.sizes[i] = float_max(all.sizes[i], float3_distance(all.centres[i], builder_corner_at(g, f, j)));
        }
        all.order[i] = i;
    }
    if (count) {
        builder_balls_part(&all, 0, count);
    }
    return all;
}

static void builder_balls_free(builder_balls* all) {
    zox_free(all->normals);
    zox_free(all->centres);
    zox_free(all->sizes);
    zox_free(all->order);
    zox_free(all->balls);
}

// what's looked for: what's within reach metres of a place, or by a line from it, wide metres wider for each it goes
typedef struct {
    float3 at, way;
    float reach, wide;
} builder_balls_look;

static byte builder_balls_within(const builder_balls_look* look, float3 centre, float size) {
    const float3 off = float3_sub(centre, look->at);
    const float reach = look->reach + size;
    return float3_dot(off, off) < reach * reach;
}

static byte builder_balls_by(const builder_balls_look* look, float3 centre, float size) {
    const float3 off = float3_sub(centre, look->at);
    const float ahead = float_max(0, float3_dot(off, look->way)), reach = size + look->wide * (ahead + size) + 0.0001f;
    const float3 beside = float3_sub(off, float3_scale(look->way, ahead));       // not by squares: a bolt far off is lost in theirs
    return float3_dot(beside, beside) <= reach * reach;
}

// the faces that could touch what's looked for, into faces: how many
static int builder_balls_find(const builder_balls* all, const builder_balls_look* look, byte (*touches)(const builder_balls_look*, float3, float), int* faces) {
    int count = 0;
    for (int i = 0; i < all->count;) {
        const builder_ball_of* ball = &all->balls[i];
        const byte in = touches(look, ball->centre, ball->size);
        for (int j = ball->first; in && j < ball->first + ball->count; j++) {
            const int face = all->order[j];
            if (touches(look, all->centres[face], all->sizes[face])) {
                faces[count++] = face;
            }
        }
        i = in ? i + 1 : ball->past;
    }
    return count;
}

// is a point inside: faces a line from it that way goes out through, less those it goes in through (shapes in each other are both counted). faces: room for all
static byte builder_balls_contain_by(const builder_balls* all, float3 at, float3 way, int* faces) {
    const builder_balls_look look = { .at = at, .way = way };
    const int count = builder_balls_find(all, &look, builder_balls_by, faces);
    int through = 0;
    for (int k = 0; k < count; k++) {
        const int i = faces[k];
        const builder_face* f = &all->g->faces[i];
        const float facing = float3_dot(all->normals[i], way);
        const float distance = fabsf(facing) > 0.00001f ? float3_dot(float3_sub(builder_corner_at(all->g, f, 0), at), all->normals[i]) / facing : -1;
        if (distance > 0 && builder_face_has(all->g, f, all->normals[i], float3_add(at, float3_scale(way, distance)))) {
            through += facing > 0 ? 1 : -1;
        }
    }
    return through > 0;
}

// by one line, along nothing that's built
static byte builder_balls_contain(const builder_balls* all, float3 at, int* faces) {
    return builder_balls_contain_by(all, at, (float3) { 0.5377f, 0.6413f, 0.5472f }, faces);
}

// by most of three: a line through an edge can miss both its faces
static byte builder_balls_contain_surely(const builder_balls* all, float3 at, int* faces) {
    const float3 ways[] = { { 0.5377f, 0.6413f, 0.5472f }, { -0.7291f, 0.5113f, -0.4550f }, { 0.2317f, -0.6719f, 0.7035f } };
    byte in = 0;
    for (int i = 0; i < 3; i++) {
        in += builder_balls_contain_by(all, at, ways[i], faces);
    }
    return in > 1;
}
