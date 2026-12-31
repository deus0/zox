// the land a map shows: a voxel terrain from above (its tunks), or a 2D one's tiles (chunks2), its blocks its map's

static inline byte map_land2(ecs* world, entity terrain) {
    return zox_has(terrain, Chunk2Parent);
}

static inline byte map_has_land(ecs* world, entity terrain) {
    return map_land2(world, terrain) || zox_has(terrain, TunkLinks);
}

// blocks across a chunk
static inline int map_chunk_length(ecs* world, entity terrain) {
    return map_land2(world, terrain) ? chunk2_length : octree_size(zox_getv(terrain, NodeDepth));
}

static inline float map_block_scale(ecs* world, entity terrain) {
    return map_land2(world, terrain) ? zox_getv(terrain, Scale1) : zox_getv(terrain, BlockScale);
}

// where one is, a map's across and up its x and z
static inline float3 map_position(ecs* world, entity e) {
    if (zox_has(e, Position3D)) {
        return zox_getv(e, Position3D);
    }
    const float2 at = zox_getv(e, Position2);
    return (float3) { at.x, 0, at.y };
}

// the turn of one's arrow, up as it's drawn: a 2D one's own is the other way round, and 0 has its top to the right
static inline float map_facing(ecs* world, entity e) {
    if (!zox_has(e, Rotation3D)) {
        return zox_has(e, Rotation2) ? -zox_getv(e, Rotation2) - 90 * degrees_to_radians : 0;
    }
    return quaternion_to_euler(zox_getv(e, Rotation3D)).y + (zox_maps_flip_z ? 180 * degrees_to_radians : 0);
}

// a player's realm's
static entity map_land(ecs* world, entity realm) {
    const entity terrain = zox_get_link(world, realm, TerrainLink);
    return zox_valid(terrain) ? terrain : zox_get_child_by_id(world, realm, zox_id(Chunk2Parent));
}

// draws a 2D land's tiles round the one at, each its block's colour, black where there's none
static void draw_map_tiles(ecs* world, entity terrain, int2 at, int2 texels, int blocks_per_texel, TextureData* data) {
    const entity realm = zox_get_parent(world, terrain);
    const int sx = zox_maps_flip_x ? -1 : 1, sy = zox_maps_flip_z ? -1 : 1;
    color colors[256];
    for (int i = 0; i < 256; i++) {
        colors[i] = color_black;
    }
    zox_each_child(world, realm, zox_id(Block2), block) {
        colors[zox_getv(block, TilemapIndex)] = zox_getv(block, Color);
    }
    for (int i = 0; i < texels.x * texels.y; i++) {
        data->value[i] = color_black;
    }
    zox_each_child(world, terrain, zox_id(Chunk2), chunk) {
        const int2 position = zox_getv(chunk, Chunk2Position);
        const TileNode* tiles = zox_get(chunk, TileNode);
        const int2 from = { position.x * chunk2_length, position.y * chunk2_length };
        for (int ty = 0; ty < texels.y; ty++) {
            const int y = at.y + (ty - texels.y / 2) * blocks_per_texel * sy - from.y;
            for (int tx = 0; y >= 0 && y < chunk2_length && tx < texels.x; tx++) {
                const int x = at.x + (tx - texels.x / 2) * blocks_per_texel * sx - from.x;
                if (x >= 0 && x < chunk2_length) {
                    data->value[tx + ty * texels.x] = colors[(byte) getv_TileNode(tiles, chunk2_depth, (byte2) { x, y })];
                }
            }
        }
    }
}
