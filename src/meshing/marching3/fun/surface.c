// A marching cubes surface of a grid of voxels, on their own grid
//  - a cube's corners are 8 voxels' middles. The surface crosses each of its sides that goes from a solid one to air, half way: the face
//    between the two, so a flat wall is where it was
//  - the crossings of a cube are joined round its faces into loops, each face the same from both sides, so there are no holes. Where a face has
//    solids at two corners across from each other they're kept apart, as the voxels are
//  - then each point settles between those it's joined to, along its own side of the grid only: steps are gone, and a thin thing
//    can't fall away, as no point passes a voxel's middle

typedef struct {
    int3 size;                      // with a voxel of air round it
    byte* voxels;                   // values, 0 air: x, y, z
} MarchingGrid;

typedef struct {
    float3 at;                      // voxels, a voxel's middle whole
    byte axis;                      // the way it moves
    byte value;                     // of its solid end
} MarchingPoint;

typedef struct {
    MarchingPoint* points;
    int count, room;
    int* triangles;                 // 3 points each, out of the solid as the voxels' faces are
    int length, triangles_room;
    int2* joins;                    // points beside each other, once each
    int joined, joins_room;
} MarchingSurface;

static inline byte marching_voxel(const MarchingGrid* g, int3 p) {
    return g->voxels[((size_t) p.x * g->size.y + p.y) * g->size.z + p.z];
}

static inline float* marching_axis(float3* p, byte axis) {
    return axis == 0 ? &p->x : axis == 1 ? &p->y : &p->z;
}

static void dispose_marching_surface(MarchingSurface* s) {
    free(s->points);
    free(s->triangles);
    free(s->joins);
    *s = (MarchingSurface) { 0 };
}

// its side between two corners (bits x 1, y 2, z 4), 0 to 11
static inline byte marching_side(byte a, byte b) {
    const byte axis = (a ^ b) >> 1, low = a & b;
    return axis * 4 + ((low >> ((axis + 1) % 3)) & 1) * 2 + ((low >> ((axis + 2) % 3)) & 1);
}

static inline void marching_triangle(MarchingSurface* s, int a, int b, int c) {
    if (s->length + 3 > s->triangles_room) {
        s->triangles_room = int_max(3072, s->triangles_room * 2);
        s->triangles = realloc(s->triangles, s->triangles_room * sizeof(int));
    }
    s->triangles[s->length++] = a;
    s->triangles[s->length++] = b;
    s->triangles[s->length++] = c;
}

static inline void marching_join(MarchingSurface* s, int a, int b) {
    if (s->joined == s->joins_room) {
        s->joins_room = int_max(2048, s->joins_room * 2);
        s->joins = realloc(s->joins, s->joins_room * sizeof(int2));
    }
    s->joins[s->joined++] = (int2) { a, b };
}

// the point of a side from p along axis, made the first time it's asked for; slices: the points of two slices of x
static int marching_point(MarchingSurface* s, const MarchingGrid* g, int* slices, int3 p, byte axis) {
    int* at = &slices[(((size_t) (p.x & 1) * g->size.y + p.y) * g->size.z + p.z) * 3 + axis];
    if (!*at) {
        if (s->count == s->room) {
            s->room = int_max(1024, s->room * 2);
            s->points = realloc(s->points, s->room * sizeof(MarchingPoint));
        }
        MarchingPoint point = { .at = { p.x, p.y, p.z }, .axis = axis };
        *marching_axis(&point.at, axis) += 0.5f;
        const byte low = marching_voxel(g, p);
        point.value = low ? low : marching_voxel(g, (int3) { p.x + (axis == 0), p.y + (axis == 1), p.z + (axis == 2) });
        s->points[s->count++] = point;
        *at = s->count;
    }
    return *at - 1;
}

// a cube's crossings joined: round each face, seen from out of it, from where it goes into a solid to where it comes out
static void marching_cube(MarchingSurface* s, const MarchingGrid* g, int* slices, int3 p, const byte* solid) {
    signed char next[12];
    memset(next, -1, sizeof(next));
    int points[12];
    for (byte face = 0; face < 6; face++) {
        const byte axis = face >> 1, side = face & 1, u = 1 << ((axis + 1) % 3), w = 1 << ((axis + 2) % 3), from = side << axis;
        const byte round[4] = { from, side ? from | u : from | w, from | u | w, side ? from | w : from | u };
        for (byte i = 0; i < 4; i++) {
            if (solid[round[i]] || !solid[round[(i + 1) % 4]]) {
                continue;
            }
            byte j = i + 1;
            while (solid[round[(j + 1) % 4]]) {
                j++;
            }
            next[marching_side(round[i], round[(i + 1) % 4])] = marching_side(round[j % 4], round[(j + 1) % 4]);
        }
    }
    for (byte i = 0; i < 12; i++) {
        if (next[i] >= 0) {
            const byte axis = i >> 2, u = (i >> 1) & 1, w = i & 1;
            int corner[3] = { p.x, p.y, p.z };
            corner[(axis + 1) % 3] += u;
            corner[(axis + 2) % 3] += w;
            points[i] = marching_point(s, g, slices, (int3) { corner[0], corner[1], corner[2] }, axis);
        }
    }
    for (byte i = 0; i < 12; i++) {
        if (next[i] < 0) {
            continue;
        }
        int loop[12], length = 0;
        for (signed char at = i; next[at] >= 0;) {
            const signed char then = next[at];
            loop[length++] = points[at];
            next[at] = -1;
            at = then;
        }
        for (int j = 0; j < length; j++) {      // the cube past that face has it the other way round
            if (loop[j] < loop[(j + 1) % length]) {
                marching_join(s, loop[j], loop[(j + 1) % length]);
            }
        }
        for (int j = 1; j + 1 < length; j++) {
            marching_triangle(s, loop[0], loop[j], loop[j + 1]);
        }
    }
}

static void marching_settle(MarchingSurface* s, int times) {
    float* sums = malloc(int_max(1, s->count) * sizeof(float));
    int* counts = calloc(int_max(1, s->count), sizeof(int));
    for (int i = 0; i < s->joined; i++) {
        counts[s->joins[i].x]++;
        counts[s->joins[i].y]++;
    }
    for (int time = 0; time < times; time++) {
        memset(sums, 0, s->count * sizeof(float));
        for (int i = 0; i < s->joined; i++) {
            const int a = s->joins[i].x, b = s->joins[i].y;
            sums[a] += *marching_axis(&s->points[b].at, s->points[a].axis);
            sums[b] += *marching_axis(&s->points[a].at, s->points[b].axis);
        }
        for (int i = 0; i < s->count; i++) {
            float* at = marching_axis(&s->points[i].at, s->points[i].axis);
            const float middle = floorf(*at) + 0.5f, to = sums[i] / counts[i] * (1 - marching_back) + middle * marching_back;
            *at = float_max(middle - 0.49f, float_min(middle + 0.49f, *at + (to - *at) * 0.7f));
        }
    }
    free(sums);
    free(counts);
}

static MarchingSurface create_marching_surface(const MarchingGrid* g, int times) {
    MarchingSurface s = { 0 };
    const size_t slice = (size_t) g->size.y * g->size.z * 3;
    int* slices = calloc(slice * 2, sizeof(int));
    int3 p;
    for (p.x = 0; p.x < g->size.x - 1; p.x++) {
        memset(slices + ((p.x + 1) & 1) * slice, 0, slice * sizeof(int));
        for (p.y = 0; p.y < g->size.y - 1; p.y++) for (p.z = 0; p.z < g->size.z - 1; p.z++) {
            byte solid[8], solids = 0;
            for (byte i = 0; i < 8; i++) {
                solid[i] = marching_voxel(g, (int3) { p.x + (i & 1), p.y + ((i >> 1) & 1), p.z + (i >> 2) }) != 0;
                solids += solid[i];
            }
            if (solids && solids < 8) {
                marching_cube(&s, g, slices, p, solid);
            }
        }
    }
    free(slices);
    marching_settle(&s, times);
    return s;
}
