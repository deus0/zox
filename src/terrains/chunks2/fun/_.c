// a tile terrain as colliders2 reads it, gathered once for a run of bodies on it: its realm's solid blocks and its
//  chunks' trees (trees: room for each of its children)
static collider_grid2 tile_ground(ecs* world, entity terrain, collider_tree2* trees) {
    collider_grid2 ground = { .trees = trees, .depth = chunk2_depth, .stride = sizeof(TileNode) };
    if (!zox_valid(terrain) || !zox_has(terrain, Chunk2Parent) || !zox_has(terrain, Scale1)) {
        return ground;
    }
    ground.scale = zox_getv(terrain, Scale1);
    iter blocks = zox_children(world, zox_get_parent(world, terrain));
    while (zox_children_next(blocks)) {
        for (int i = 0; i < blocks.count; i++) {
            const entity block = blocks.entities[i];
            if (zox_has(block, Block2) && zox_getv(block, TilemapIndex)) {
                ground.solid[zox_getv(block, TilemapIndex)] = zox_getv(block, BlockCollider) == zox_block_solid;
            }
        }
    }
    iter chunks = zox_children(world, terrain);
    while (zox_children_next(chunks)) {
        for (int i = 0; i < chunks.count; i++) {
            const entity chunk = chunks.entities[i];
            if (zox_has(chunk, Chunk2)) {
                trees[ground.count++] = (collider_tree2) { zox_get(chunk, TileNode), zox_getv(chunk, Chunk2Position) };
            }
        }
    }
    return ground;
}

int2 tile_at_position(float2 position, float scale) {
    return (int2) { (int) floorf(position.x / scale), (int) floorf(position.y / scale) };
}

// the bodies with their middles this near a place, by the chunks it reaches. Returns how many, at most max
int find_bodies2_near(ecs* world, entity terrain, float2 at, float radius, entity* bodies, int max) {
    const float scale = zox_getv(terrain, Scale1);
    const int2 from = chunk2_world_to_chunk(tile_at_position((float2) { at.x - radius, at.y - radius }, scale));
    const int2 to = chunk2_world_to_chunk(tile_at_position((float2) { at.x + radius, at.y + radius }, scale));
    int count = 0;
    for (int y = from.y; y <= to.y; y++) {
        for (int x = from.x; x <= to.x; x++) {
            const entity chunk = find_chunk2(world, terrain, (int2) { x, y });
            const Chunk2Entities* entities = chunk ? zox_get(chunk, Chunk2Entities) : NULL;
            for (int i = 0; entities && i < entities->length && count < max; i++) {
                const entity e = entities->value[i];
                if (zox_valid(e) && float2_distance(zox_getv(e, Position2), at) <= radius) {
                    bodies[count++] = e;
                }
            }
        }
    }
    return count;
}
