// chips flying off a hit block: cubes the size of its model's voxels in its colours, lit as it is, from where it's hit
//  (block_chips_hit), more from its middle as it breaks (block_chips_break); none off a block with no model of its own.
//  A smashable one's are its own voxels (fun/smash.c)
void spawn_block_chips(ecs* world, entity chunk, entity meta, byte3 position, float3 from, float3 normal, float spread,
    float block_scale, byte count, uint seed)
{
    const entity model = zox_is_linked_any(world, meta, ModelLink) ? get_model_vox(world, zox_get_link(world, meta, ModelLink)) : 0;
    if (!model || !zox_has(model, ColorRGBs) || !zox_has(model, NodeDepth)) {
        return;
    }
    const particle3_burst burst = {
        .position = from,
        .jitter = float3_single(spread),
        .velocity = float3_add(float3_scale(normal, block_chips_speed), (float3) { 0, block_chips_up, 0 }),
        .spread = float3_single(block_chips_spread),
        .gravity = zox_default_gravity,
        .life = block_chips_life,
        .count = count,
        .prefab = prefab_particle3_cube,
        .size = block_scale / (octree_size(zox_getv(model, NodeDepth)) * vox_model_scale),
        .lit = 1,
        .brightness = get_block_vox_brightness(world, chunk, position, zox_light_sky),
        .block_brightness = get_block_vox_brightness(world, chunk, position, zox_light_block),
    };
    spawn_particle3_burst(world, model, &burst, seed);
}
