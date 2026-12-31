// tst: tile_looks, tiles look as their block's rules say (PlaceRules) by what's beside them
//  - a chunk with a hole and a wall of another chunk's at its edge: a side open gives its look, round a hole's corners too,
//    a tile past which there's no chunk stays plain
//  - a tile taken from the other chunk's edge changes the look of the one beside it here
static entity tile_looks_chunk, tile_looks_mesh, tile_looks_east, tile_looks_atlas;

static void tile_looks_setup(ecs* world) {
    const entity realm = zox_new();
    const entity graph = texture_graph_fill;
    spawn_block2_graph(world, realm, 1, 1, "ground", color_white, 0, graph, 0, 0);
    tile_looks_atlas = spawn_tilemap2(world, realm);
    const entity parent = spawn_chunk2_parent(world, realm);
    byte tiles[chunk2_length * chunk2_length];
    memset(tiles, 1, sizeof(tiles));
    tiles[5 + 5 * chunk2_length] = 0;
    tile_looks_chunk = spawn_chunk2(world, parent, int2_zero, tiles);
    memset(tiles, 1, sizeof(tiles));
    tiles[20 * chunk2_length] = 0;
    tile_looks_east = spawn_chunk2(world, parent, (int2) { 1, 0 }, tiles);
    zox_setv(parent, Scale1, 1);
    const entity material = zox_ins(world, prefab_material);    // with no shader: it runs with no gpu, nothing's drawn
    zox_setv(material, BlockMaterial, zox_block_material_solid);
    zox_link(world, material, MeshTextureLink, tile_looks_atlas);
    zox_set_parent(world, material, parent);
    zox_add(parent, MeshChunk2Parent);
}

// the look drawn at a place in tiles, -1 for none
static int tile_look_drawn(ecs* world, float2 at) {
    const MeshVertices2D* vertices = zox_get(tile_looks_mesh, MeshVertices2D);
    const float2* uvs = zox_get(tile_looks_mesh, MeshUVs)->value;
    const TilemapUVs* origins = zox_get(tile_looks_atlas, TilemapUVs);
    for (int i = 0; i < vertices->length; i += 4) {
        const float2 from = vertices->value[i], to = vertices->value[i + 2];
        for (int look = 0; at.x > from.x && at.x < to.x && at.y > from.y && at.y < to.y && look < block2_looks; look++) {
            const float2 origin = origins->value[block2_uv(1, look)];
            if (origin.x == uvs[i].x && origin.y == uvs[i].y) {
                return look;
            }
        }
    }
    return -1;
}

static byte tile_looks_ready(ecs* world) {
    static byte phase;
    if (!phase) {
        tile_looks_setup(world);
        phase = 1;
        return 0;
    }
    zox_tst_waiting = "the chunk's mesh";
    tile_looks_mesh = get_chunk2_mesh(world, tile_looks_chunk, zox_block_material_solid);
    if (!tile_looks_mesh || zox_has(tile_looks_mesh, GenerateTileMesh2) || !zox_get(tile_looks_mesh, MeshVertices2D)->length) {
        return 0;
    }
    if (phase == 1) {
        const struct { const char* name; float2 at; int look; } wants[] = {
            { "the hole", { 5.5f, 5.5f }, -1 },
            { "under the hole", { 5.25f, 4.75f }, block2_look_level },
            { "the lower half under the hole", { 5.25f, 4.25f }, block2_look_plain },
            { "right of the hole", { 6.25f, 5.25f }, block2_look_pillar },
            { "past the hole's corner", { 4.75f, 4.75f }, block2_look_inside },
            { "away from it", { 12.25f, 12.25f }, block2_look_plain },
            { "beside the other chunk's gap", { 31.75f, 20.25f }, block2_look_pillar },
            { "beside the other chunk's wall", { 31.75f, 10.25f }, block2_look_plain },
            { "where no chunk is beside it", { 0.25f, 0.25f }, block2_look_plain } };
        for (int i = 0; i < sizeof(wants) / sizeof(*wants); i++) {
            const int look = tile_look_drawn(world, wants[i].at);
            zox_tst_check(look == wants[i].look, "%s has look [%i], not [%i]", wants[i].name, look, wants[i].look);
        }
        chunk2_write_tile(world, tile_looks_east, (int2) { 0, 10 }, 0);
        phase = 2;
        zox_tst_check(zox_has(tile_looks_mesh, GenerateTileMesh2), "an edit beside the chunk didn't mesh it again");
        return !zox_has(tile_looks_mesh, GenerateTileMesh2);
    }
    return 1;
}

static void tile_looks_check(ecs* world) {
    const int look = tile_look_drawn(world, (float2) { 31.75f, 10.25f });
    zox_tst_check(look == block2_look_pillar, "beside the tile taken the look is [%i]", look);
}
