// A chunk's tiles as quads: a whole leaf of its tree one, but where the blocks' rules (PlaceRules) give some of its tiles another
//  look than their plain one it's split down to those, and such a tile to its quarters
#define tile_mesh2_side (chunk2_length + 2)     // a tile more each way: the chunks' beside it
#define tile_mesh2_mixed 255                    // not one look all over it

typedef struct {
    const TilemapUVs* atlas;
    const PlaceBlocks* blocks;                  // NULL: every tile plain
    byte tiles[tile_mesh2_side * tile_mesh2_side];
    byte looks[chunk2_length * chunk2_length][4];   // its quarters', x bit + y bit * 2
    byte spills[chunk2_length * chunk2_length][4];  // the kind beside that lies over it, 0 none: left, right, below, above
    float2* vertices;
    float2* uvs;
    int* indices;
    int quads;
} TileMesh2Build;

static float2 tile_mesh2_origin(const TilemapUVs* atlas, byte index, byte look) {
    const int at = block2_uv(index, look);
    const byte has = at < atlas->length && atlas->value[at].x >= 0;
    return has ? atlas->value[at] : index < atlas->length ? atlas->value[index] : (float2) { -1, -1 };
}

// the tiles about it, flat, for its rules: around its chunks beside it by place as 3 to an axis, NULL past the world, where its
//  own tiles go on
static void tile_mesh2_tiles(TileMesh2Build* build, const TileNode* const around[9]) {
    byte own[chunk2_length * chunk2_length];
    to_array_TileNode(around[4], chunk2_depth, own);
    for (int y = -1; y <= chunk2_length; y++) {
        for (int x = -1; x <= chunk2_length; x++) {
            const int2 chunk = { x < 0 ? 0 : x < chunk2_length ? 1 : 2, y < 0 ? 0 : y < chunk2_length ? 1 : 2 };
            const TileNode* beside = around[chunk.y * 3 + chunk.x];
            const byte is_own = (chunk.x == 1 && chunk.y == 1) || !beside;
            const int2 at = is_own ? (int2) { int_min(int_max(x, 0), chunk2_length - 1), int_min(int_max(y, 0), chunk2_length - 1) } :
                (int2) { x - (chunk.x - 1) * chunk2_length, y - (chunk.y - 1) * chunk2_length };
            build->tiles[(y + 1) * tile_mesh2_side + x + 1] = is_own ? own[at.y * chunk2_length + at.x] :
                getv_TileNode(beside, chunk2_depth, (byte2) { at.x, at.y });
        }
    }
}

// whether the atlas has index lying over others (block2_look_spill_*)
static byte tile_mesh2_spills(const TilemapUVs* atlas, byte index) {
    const int at = block2_uv(index, block2_look_spill_level);
    return at < atlas->length && atlas->value[at].x >= 0;
}

// chunk's place: the same tile rolls the same looks however often it's meshed
static void tile_mesh2_looks(ecs* world, TileMesh2Build* build, int2 chunk) {
    for (int y = 0; y < chunk2_length; y++) {
        for (int x = 0; x < chunk2_length; x++) {
            byte* looks = build->looks[y * chunk2_length + x];
            const byte* own = &build->tiles[(y + 1) * tile_mesh2_side + x + 1];
            memset(looks, 0, 4);
            const byte beside[4] = { own[-1], own[1], own[-tile_mesh2_side], own[tile_mesh2_side] };
            for (byte i = 0; i < 4; i++) {
                const byte over = *own && beside[i] && beside[i] != *own && tile_mesh2_spills(build->atlas, beside[i]) &&
                    (beside[i] < *own || !tile_mesh2_spills(build->atlas, *own));
                build->spills[y * chunk2_length + x][i] = over ? beside[i] : 0;
            }
            if (!build->blocks->rules[*own]) {
                continue;
            }
            byte around[27] = { 0 };
            for (byte i = 0; i < 9; i++) {
                around[9 + i] = own[(i / 3 - 1) * tile_mesh2_side + i % 3 - 1];
            }
            const uint seed = position_seed2(*own, chunk2_local_to_world(chunk, (int2) { x, y }));
            for (byte i = 0; i < 4; i++) {
                looks[i] = place_look(world, build->blocks, around, (int3) { i & 1 ? 1 : -1, i >> 1 ? 1 : -1, 1 }, seed);
            }
        }
    }
}

// the one look of these tiles, mixed if they've more
static byte tile_mesh2_look(const TileMesh2Build* build, int x, int y, int length) {
    if (!build->blocks) {
        return 0;
    }
    static const byte none[4] = { 0 };
    const byte look = build->looks[y * chunk2_length + x][0];
    for (int ty = y; ty < y + length; ty++) {
        for (int tx = x; tx < x + length; tx++) {
            const byte* looks = build->looks[ty * chunk2_length + tx];
            if (looks[0] != look || looks[1] != look || looks[2] != look || looks[3] != look || memcmp(build->spills[ty * chunk2_length + tx], none, 4)) {
                return tile_mesh2_mixed;
            }
        }
    }
    return look;
}

// a quad of tiles, counted only while build has nowhere to write it
static void tile_mesh2_quad(TileMesh2Build* build, float2 from, float length, byte index, byte look) {
    const float2 origin = tile_mesh2_origin(build->atlas, index, look);
    if (origin.x < 0) {
        return;
    }
    if (build->vertices) {
        static const int corners[] = { 0, 1, 2, 0, 2, 3 };
        const int first = build->quads * 4;
        build->vertices[first] = from;
        build->vertices[first + 1] = (float2) { from.x + length, from.y };
        build->vertices[first + 2] = (float2) { from.x + length, from.y + length };
        build->vertices[first + 3] = (float2) { from.x, from.y + length };
        for (int i = 0; i < 4; i++) {
            build->uvs[first + i] = origin;
        }
        for (int i = 0; i < 6; i++) {
            build->indices[build->quads * 6 + i] = first + corners[i];
        }
    }
    build->quads++;
}

static void tile_mesh2_emit(TileMesh2Build* build, const TileNode* node, int x, int y, int length) {
    const TileNode* children = node->ptr;
    if (!children && !node->value) {
        return;
    }
    const byte look = children ? tile_mesh2_mixed : tile_mesh2_look(build, x, y, length);
    if (look != tile_mesh2_mixed) {
        tile_mesh2_quad(build, (float2) { x, y }, length, node->value, look);
        return;
    }
    const int half = length / 2;
    for (int i = 0; i < 4; i++) {
        if (half) {
            tile_mesh2_emit(build, children ? children + i : node, x + (i & 1) * half, y + (i >> 1) * half, half);
        } else {
            const float2 at = { x + (i & 1) * 0.5f, y + (i >> 1) * 0.5f };
            const byte* spills = build->spills[y * chunk2_length + x];
            tile_mesh2_quad(build, at, 0.5f, node->value, build->looks[y * chunk2_length + x][i]);
            if (spills[i & 1]) {        // after it, at its depth: drawn over it
                tile_mesh2_quad(build, at, 0.5f, spills[i & 1], block2_look_spill_pillar);
            }
            if (spills[2 + (i >> 1)]) {
                tile_mesh2_quad(build, at, 0.5f, spills[2 + (i >> 1)], block2_look_spill_level);
            }
        }
    }
}

// Tile coordinates let the shader repeat the atlas cell across each leaf.
//  - around: its tree in the middle of those beside it (tile_mesh2_tiles); blocks: the rules, NULL for none
void build_tile_mesh2(ecs* world, const TileNode* const around[9], const PlaceBlocks* blocks, int2 chunk, const TilemapUVs* atlas,
    MeshVertices2D* vertices, MeshUVs* uvs, MeshIndicies* indices)
{
    TileMesh2Build build = { .atlas = atlas, .blocks = blocks && blocks->any ? blocks : NULL };
    if (build.blocks) {
        tile_mesh2_tiles(&build, around);
        tile_mesh2_looks(world, &build, chunk);
    }
    tile_mesh2_emit(&build, around[4], 0, 0, chunk2_length);
    resize_MeshVertices2D(vertices, 4 * build.quads);
    resize_MeshUVs(uvs, 4 * build.quads);
    resize_MeshIndicies(indices, 6 * build.quads);
    if (build.quads) {
        build.vertices = vertices->value;
        build.uvs = uvs->value;
        build.indices = indices->value;
        build.quads = 0;
        tile_mesh2_emit(&build, around[4], 0, 0, chunk2_length);
    }
}
