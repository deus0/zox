// no block between two places that can't be seen past, looked at every half tile: one stands in the way (solid), a liquid's looked over
byte tile_line_clear(ecs* world, entity terrain, float2 a, float2 b) {
    collider_tree2 trees[zox_get_children_count(world, terrain) + 1];
    collider_grid2 ground = tile_ground(world, terrain, trees);
    if (!(ground.scale > 0)) {
        return 1;
    }
    zox_each_child(world, zox_get_parent(world, terrain), zox_id(Block2), block) {
        if (zox_getv(block, BlockMaterial) != zox_block_material_solid) {
            ground.solid[zox_getv(block, TilemapIndex)] = 0;
        }
    }
    const int steps = (int) (float2_distance(a, b) / (ground.scale * 0.5f));
    for (int i = 1; i < steps; i++) {
        const float t = (float) i / steps;
        const int2 tile = tile_at_position((float2) { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t }, ground.scale);
        if (collider_grid2_solid(&ground, tile.x, tile.y)) {
            return 0;
        }
    }
    return 1;
}

// which tiles of a box can't be walked on, a row after another from its lowest
void read_solid_tiles(ecs* world, entity terrain, int2 from, int2 size, byte* solid) {
    collider_tree2 trees[zox_get_children_count(world, terrain) + 1];
    collider_grid2 ground = tile_ground(world, terrain, trees);
    for (int i = 0; i < size.x * size.y; i++) {
        solid[i] = collider_grid2_solid(&ground, from.x + i % size.x, from.y + i / size.x);
    }
}
