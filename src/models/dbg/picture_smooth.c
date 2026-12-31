// a model's surface through its voxels, as marching cubes make one, with no steps: the corners its open faces share are let go, each to the middle of
//  those it's joined to, with a pull back to where it was. Every face stays, its corners moved, so it's drawn as fast as the voxels are
#define picture_smooth_times 80
#define picture_smooth_lit 12           // and its light, which shows less than a tenth of a step
#define picture_smooth_back 0.04f       // the pull back: steps closer than about 1 / its square root are gone, what's bigger is a shape and stays

typedef struct {
    int3 from;                      // a corner of its voxels
    float open;                     // of the voxels round it
    int voxels;                     // how many share it
} PicturePoint;

typedef struct {
    PicturePoint* points;
    float3* at;                     // voxels
    float3* out;                    // the way it faces
    int count;
    int* faces;                     // 4 a face of a voxel seen, 6 a voxel, 1 + its point: 0 it's closed
} PictureSmooth;

static const int3 picture_ways[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };

// a face's corner, round it one way seen from out of it
static int3 picture_corner(int3 voxel, int3 way, byte corner) {
    const int3 side = { way.y, way.z, way.x }, other = { way.z, way.x, way.y };     // twice from its middle, then half
    const int a = corner == 1 || corner == 2 ? 1 : -1, b = corner > 1 ? 1 : -1;
    return (int3) { voxel.x + (1 + way.x + side.x * a + other.x * b) / 2, voxel.y + (1 + way.y + side.y * a + other.y * b) / 2,
        voxel.z + (1 + way.z + side.z * a + other.z * b) / 2 };
}

// each value of a point near the middle of those a face's side joins it to, with a pull back to where it was
static void picture_relax(const PictureSmooth* m, int faces, float3* values, const float3* from, float back, float3* sum, int* joined) {
    memset(sum, 0, m->count * sizeof(float3));
    memset(joined, 0, m->count * sizeof(int));
    for (int i = 0; i < faces * 4; i += 4) {
        for (byte j = 0; j < 4 && m->faces[i]; j++) {
            const int a = m->faces[i + j] - 1, b = m->faces[i + (j + 1) % 4] - 1;
            sum[a] = float3_add(sum[a], values[b]);
            sum[b] = float3_add(sum[b], values[a]);
            joined[a]++;
            joined[b]++;
        }
    }
    for (int i = 0; i < m->count; i++) {
        values[i] = float3_lerp(values[i], float3_lerp(float3_scale(sum[i], 1.0f / joined[i]), from[i], back), 0.7f);
    }
}

static PictureSmooth create_picture_smooth(const PictureVoxels* v, const float* open) {
    const int edge = v->side + 1, faces = v->count * 6;
    PictureSmooth m = { .points = malloc((size_t) v->count * 8 * sizeof(PicturePoint)), .faces = calloc((size_t) faces * 4, sizeof(int)) };
    int* there = calloc((size_t) edge * edge * edge, sizeof(int));
    for (int i = 0; i < faces; i++) {
        const int3 voxel = v->places[i / 6], way = picture_ways[i % 6], next = int3_add(voxel, way);
        for (byte j = 0; j < 4 && !picture_voxel(v, next.x, next.y, next.z); j++) {
            const int3 p = picture_corner(voxel, way, j);
            int* point = &there[((size_t) p.x * edge + p.y) * edge + p.z];
            if (!*point) {
                m.points[m.count++] = (PicturePoint) { .from = p };
                *point = m.count;
            }
            m.points[*point - 1].open += open[i / 6];
            m.points[*point - 1].voxels++;
            m.faces[i * 4 + j] = *point;
        }
    }
    free(there);
    m.at = malloc(int_max(1, m.count) * sizeof(float3));
    m.out = calloc(int_max(1, m.count), sizeof(float3));
    float3* from = malloc(int_max(1, m.count) * sizeof(float3));
    float3* sum = malloc(int_max(1, m.count) * sizeof(float3));
    int* joined = malloc(int_max(1, m.count) * sizeof(int));
    for (int i = 0; i < m.count; i++) {
        m.at[i] = from[i] = (float3) { m.points[i].from.x, m.points[i].from.y, m.points[i].from.z };
        m.points[i].open /= m.points[i].voxels;
    }
    for (int i = 0; i < picture_smooth_times; i++) {
        picture_relax(&m, faces, m.at, from, picture_smooth_back, sum, joined);
    }
    // a point faces as its faces do
    for (int i = 0; i < faces * 4; i += 4) {
        if (!m.faces[i]) {
            continue;
        }
        const float3 a = m.at[m.faces[i] - 1], b = m.at[m.faces[i + 1] - 1], c = m.at[m.faces[i + 2] - 1], d = m.at[m.faces[i + 3] - 1];
        const int3 way = picture_ways[i / 4 % 6];
        float3 out = float3_cross(float3_sub(c, a), float3_sub(d, b));
        out = float3_scale(out, out.x * way.x + out.y * way.y + out.z * way.z < 0 ? -1 : 1);
        for (byte j = 0; j < 4; j++) {
            m.out[m.faces[i + j] - 1] = float3_add(m.out[m.faces[i + j] - 1], out);
        }
    }
    for (int i = 0; i < m.count; i++) {
        m.out[i] = float3_length(m.out[i]) > 0.001f ? float3_normalize(m.out[i]) : (float3) { 0, 1, 0 };
    }
    for (int i = 0; i < picture_smooth_lit; i++) {
        picture_relax(&m, faces, m.out, m.out, 0, sum, joined);
    }
    free(from);
    free(sum);
    free(joined);
    return m;
}

static void dispose_picture_smooth(PictureSmooth* m) {
    free(m->points);
    free(m->at);
    free(m->out);
    free(m->faces);
}
