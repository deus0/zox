// no solid box between two points: walls that are no blocks, a build's or a level's (colliders)
static byte sense_boxes_clear(ecs* world, float3 a, float3 b) {
    collider_boxes3 boxes = collider_boxes3_gather(world);
    float along;
    float3 normal;
    const byte clear = collider_boxes3_ray(&boxes, a, b, &along, &normal) < 0;
    collider_boxes3_dispose(&boxes);
    return clear;
}

// no block between two points, sampled every half block, nor a solid box. terrain: 0 in a world with none
static byte sense_line_clear(ecs* world, entity terrain, float3 a, float3 b) {
    if (!sense_boxes_clear(world, a, b)) {
        return 0;
    }
    if (!zox_valid(terrain)) {
        return 1;
    }
    const float scale = zox_getv(terrain, BlockScale);
    const int steps = (int) (float3_distance(a, b) / (0.5f * scale));
    for (int i = 1; i < steps; i++) {
        const float3 p = float3_add(a, float3_scale(float3_sub(b, a), (float) i / steps));
        if (terrain_voxel_at(world, terrain, real_position_to_block_position(p, scale))) {
            return 0;
        }
    }
    return 1;
}
