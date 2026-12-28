// no block between two points, sampled every half block
static inline byte sense_line_clear(ecs* world, entity terrain, float3 a, float3 b) {
    const float scale = zox_getv(terrain, BlockScale);
    const int steps = (int) (float3_distance(a, b) / (0.5f * scale));
    for (int i = 1; i < steps; i++) {
        const float3 p = float3_add(a, float3_scale(float3_sub(b, a), (float) i / steps));
        if (terrain_voxel_at(world, terrain, real_position_to_block_position(p, scale)) > 0) {
            return 0;
        }
    }
    return 1;
}
