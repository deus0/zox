// tst: marching_surface, a marching cubes surface is closed, out of its solid, and no point leaves the two voxels it's between
//  - a ball of three colours, two voxels touching by an edge alone and a line a voxel wide, in one grid: how much they fill is near their voxels
//  - run: bash bsh/tst.sh marching_surface --module meshing
static byte tst_marching_ready(ecs* world) {
    (void) world;
    return 1;
}

static byte* tst_marching_at(MarchingGrid* g, int x, int y, int z) {
    return &g->voxels[(x * g->size.y + y) * g->size.z + z];
}

static float tst_marching_fills(const MarchingSurface* s) {
    float fills = 0;
    for (int i = 0; i < s->length; i += 3) {
        const float3 a = s->points[s->triangles[i]].at, b = s->points[s->triangles[i + 1]].at, c = s->points[s->triangles[i + 2]].at;
        fills += float3_dot(a, float3_cross(b, c)) / 6;
    }
    return fills;
}

static void tst_marching_check(ecs* world) {
    (void) world;
    MarchingGrid g = { .size = { 40, 24, 24 } };
    g.voxels = calloc(g.size.x * g.size.y * g.size.z, 1);
    int voxels = 0;
    for (int x = 0; x < 20; x++) for (int y = 0; y < 20; y++) for (int z = 0; z < 20; z++) {
        const int a = x - 10, b = y - 10, c = z - 10;
        *tst_marching_at(&g, x, y, z) = a * a + b * b + c * c < 64 ? 1 + (x > 10) + (y > 10 && z > 10) : 0;
    }
    *tst_marching_at(&g, 24, 4, 4) = *tst_marching_at(&g, 25, 5, 4) = 2;
    for (int y = 4; y < 20; y++) {
        *tst_marching_at(&g, 32, y, 10) = 3;
    }
    for (int i = 0; i < g.size.x * g.size.y * g.size.z; i++) {
        voxels += g.voxels[i] != 0;
    }
    for (byte settled = 0; settled < 2; settled++) {
        MarchingSurface s = create_marching_surface(&g, settled ? marching_times : 0);
        // closed: each of its sides is there once each way round
        int open = 0, astray = 0, values[4] = { 0 };
        for (int i = 0; i < s.length; i++) {
            const int a = s.triangles[i], b = s.triangles[i % 3 == 2 ? i - 2 : i + 1];
            int there = 0;
            for (int j = 0; j < s.length; j++) {
                there += s.triangles[j] == b && s.triangles[j % 3 == 2 ? j - 2 : j + 1] == a;
            }
            open += there != 1;
        }
        const float fills = tst_marching_fills(&s);
        for (int i = 0; i < s.count; i++) {
            float3 at = s.points[i].at;
            *marching_axis(&at, s.points[i].axis) = floorf(*marching_axis(&at, s.points[i].axis));
            const int3 low = { at.x, at.y, at.z };
            const int3 high = { low.x + (s.points[i].axis == 0), low.y + (s.points[i].axis == 1), low.z + (s.points[i].axis == 2) };
            astray += !marching_voxel(&g, low) == !marching_voxel(&g, high);
            values[s.points[i].value]++;
        }
        zox_tst_check(s.length && !open, "[%i] of [%i] sides open, settled [%i]", open, s.length, settled);
        zox_tst_check(!astray, "[%i] of [%i] points off the surface, settled [%i]", astray, s.count, settled);
        zox_tst_check(fills > voxels * 0.8f && fills < voxels * 1.1f, "it fills [%f] of [%i] voxels, settled [%i]", fills, voxels, settled);
        zox_tst_check(values[1] && values[2] && values[3] && !values[0], "points of each value [%i %i %i], of none [%i]", values[1], values[2], values[3], values[0]);
        // cut where colours meet: the same surface, each triangle of one
        free(marching_cut_colours(&s));
        int mixed = 0;
        for (int i = 0; i < s.length; i += 3) {
            const byte value = s.points[s.triangles[i]].value;
            mixed += s.points[s.triangles[i + 1]].value != value || s.points[s.triangles[i + 2]].value != value;
        }
        zox_tst_check(!mixed && fabsf(tst_marching_fills(&s) - fills) < 0.1f, "[%i] triangles of two colours, it fills [%f] cut and [%f] before", mixed, tst_marching_fills(&s), fills);
        dispose_marching_surface(&s);
    }
    free(g.voxels);
}

void zox_tsts_marching3(ecs* world) {
    (void) world;
    zox_tst_add("marching_surface", tst_marching_ready, tst_marching_check, 15);
}
