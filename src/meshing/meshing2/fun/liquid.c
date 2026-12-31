// A chunk's liquid as quads, a run of it down a column one, runs beside each other that are as tall and as deep in it one
//  - a uv is not a place in a picture (the shader has that by the tile): its y is how deep it is, tiles under the surface, its x 1 for
//    what lies behind the ground: a lip into each solid tile beside it, seen where the tile's corner is cut round
//  - how deep goes on into the chunk above, no further
#define liquid_lip2 0.25f       // tiles

typedef struct {
    const TileNode* const* around;      // as tile_mesh2_tiles'
    float2* vertices;
    float2* uvs;
    int* indices;
    int quads;
    ushort liquid;
} LiquidMesh2Build;

static ushort liquid_mesh2_tile(const LiquidMesh2Build* build, int x, int y) {
    const int cx = floor_div(x, chunk2_length), cy = floor_div(y, chunk2_length);
    const TileNode* node = cx < -1 || cx > 1 || cy < -1 || cy > 1 ? NULL : build->around[(cy + 1) * 3 + cx + 1];
    return node ? getv_TileNode(node, chunk2_depth, (byte2) { x - cx * chunk2_length, y - cy * chunk2_length }) : 0;
}

static void liquid_mesh2_quad(LiquidMesh2Build* build, float2 from, float2 to, float deep, byte behind) {
    if (build->vertices) {
        static const int corners[] = { 0, 1, 2, 0, 2, 3 };
        const int first = build->quads * 4;
        const float2 places[4] = { from, { to.x, from.y }, to, { from.x, to.y } };
        for (int i = 0; i < 4; i++) {
            build->vertices[first + i] = places[i];
            build->uvs[first + i] = (float2) { behind, deep + to.y - places[i].y };
        }
        for (int i = 0; i < 6; i++) {
            build->indices[build->quads * 6 + i] = first + corners[i];
        }
    }
    build->quads++;
}

static byte liquid_mesh2_solid(const LiquidMesh2Build* build, int x, int y) {
    const ushort tile = liquid_mesh2_tile(build, x, y);
    return tile && tile != build->liquid;
}

// how deep the top of a tile is under the surface, in tiles: under a solid one it has none
static int liquid_mesh2_deep(const LiquidMesh2Build* build, int x, int y) {
    int deep = 0;
    while (y + deep + 1 < 2 * chunk2_length && liquid_mesh2_tile(build, x, y + deep + 1) == build->liquid) {
        deep++;
    }
    return deep + liquid_mesh2_solid(build, x, y + deep + 1);
}

// a run's lips into the ground beside and under it
static void liquid_mesh2_lips(LiquidMesh2Build* build, int x, int from, int to, int deep) {
    for (int side = -1; side <= 1; side += 2) {
        for (int y = from; y < to; y++) {
            if (!liquid_mesh2_solid(build, x + side, y)) {
                continue;
            }
            const int bottom = y;
            while (y + 1 < to && liquid_mesh2_solid(build, x + side, y + 1)) {
                y++;
            }
            const float at = side < 0 ? x - liquid_lip2 : x + 1;
            liquid_mesh2_quad(build, (float2) { at, bottom }, (float2) { at + liquid_lip2, y + 1 }, deep + to - y - 1, 1);
        }
    }
    if (liquid_mesh2_solid(build, x, from - 1)) {
        liquid_mesh2_quad(build, (float2) { x, from - liquid_lip2 }, (float2) { x + 1, from }, deep + to - from, 1);
    }
}

typedef struct {
    int x, from, to, deep;
} LiquidRun2;

static void liquid_mesh2_emit(LiquidMesh2Build* build) {
    LiquidRun2 open[chunk2_length];     // runs that may go on in the next column
    int count = 0;
    for (int x = 0; x <= chunk2_length; x++) {
        LiquidRun2 runs[chunk2_length];
        int found = 0;
        for (int y = 0; x < chunk2_length && y < chunk2_length; y++) {
            if (liquid_mesh2_tile(build, x, y) != build->liquid) {
                continue;
            }
            const int from = y;
            while (y + 1 < chunk2_length && liquid_mesh2_tile(build, x, y + 1) == build->liquid) {
                y++;
            }
            const LiquidRun2 run = { x, from, y + 1, liquid_mesh2_deep(build, x, y) };
            liquid_mesh2_lips(build, x, run.from, run.to, run.deep);
            runs[found++] = run;
        }
        for (int i = 0; i < count; i++) {
            byte goes_on = 0;
            for (int j = 0; j < found && !goes_on; j++) {
                if (runs[j].from == open[i].from && runs[j].to == open[i].to && runs[j].deep == open[i].deep) {
                    runs[j].x = open[i].x;
                    goes_on = 1;
                }
            }
            if (!goes_on) {
                liquid_mesh2_quad(build, (float2) { open[i].x, open[i].from }, (float2) { x, open[i].to }, open[i].deep, 0);
            }
        }
        memcpy(open, runs, found * sizeof(LiquidRun2));
        count = found;
    }
}

// around: its tree in the middle of those beside it, NULL where there's none; liquid: its TilemapIndex
void build_liquid_mesh2(const TileNode* const around[9], ushort liquid, MeshVertices2D* vertices, MeshUVs* uvs, MeshIndicies* indices) {
    LiquidMesh2Build build = { .around = around, .liquid = liquid };
    const byte any = around[4]->ptr || around[4]->value == liquid;     // all air or all rock has none
    if (any) {
        liquid_mesh2_emit(&build);
    }
    resize_MeshVertices2D(vertices, 4 * build.quads);
    resize_MeshUVs(uvs, 4 * build.quads);
    resize_MeshIndicies(indices, 6 * build.quads);
    if (build.quads) {
        build.vertices = vertices->value;
        build.uvs = uvs->value;
        build.indices = indices->value;
        build.quads = 0;
        liquid_mesh2_emit(&build);
    }
}
