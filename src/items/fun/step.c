#define step_ahead_seconds 0.2f     // of its velocity looked ahead, half a block at least

// a step it can hop up, for an npc and a player's auto jump: a solid block just past its side the way it goes, at its feet,
//  with room over it for its height and over its head (along its up, any gravity)
//  - blocks it walks through (plants, vines, bones) are no step, nor stairs, its feet climb them. Voxel terrains only
static inline byte step_ahead(ecs* world, entity e, float3 way) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(terrain, BlockScale)) {
        return 0;
    }
    const float3 gravity = zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero;
    const float3 up = physics3_up(gravity);
    const int3 up_block = physics3_up_block(gravity);
    const float scale = zox_getv(terrain, BlockScale);
    const float3 bounds = zox_getv(e, Bounds3D);
    const float3 position = zox_getv(e, Position3D);
    const float half_height = physics3_half_along(bounds, up);
    const float speed = float3_length(physics3_flatten(zox_getv(e, Velocity3D), up));
    const float reach = float_max(bounds.x, bounds.z) + float_max(speed * step_ahead_seconds, scale * 0.5f);
    const float3 feet = float3_add(float3_add(position, float3_scale(way, reach)), float3_scale(up, scale * 0.5f - half_height));
    const int3 block = real_position_to_block_position(feet, scale);
    const entity realm = zox_get_link(world, terrain, RealmLink);
    const int3 head = real_position_to_block_position(float3_add(position, float3_scale(up, half_height)), scale);
    const entity ahead = realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, block));
    const byte climbed = zox_valid(ahead) && zox_has(ahead, BlockCollider) && zox_getv(ahead, BlockCollider) == zox_block_stairs;
    if (climbed || !block_is_solid_at(world, terrain, realm, block) || block_is_solid_at(world, terrain, realm, int3_add(head, up_block))) {
        return 0;
    }
    const int height = (int) ceilf(half_height * 2 / scale);
    for (int y = 1; y <= height; y++) {
        if (block_is_solid_at(world, terrain, realm, int3_add(block, int3_scale(up_block, y)))) {
            return 0;
        }
    }
    return 1;
}
