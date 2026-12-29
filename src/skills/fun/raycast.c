// The ray a skill's hit follows: the first thing in its way — a character or a block — from origin along normal,
//  within length. The caster is never hit. Shared by shoot's projectile (sys/projectile_hit.c) and the laser (sys/laser.c)
//  - no terrain (the void or space): characters only; what was hit is a character, in data.chunk
//  - terrain: voxel collision; raycast_voxel_node fills data (data.chunk is what was hit) and returns what it is
byte skill_raycast(ecs* world, entity caster, entity terrain, float3 origin, float3 normal, float length,
    RaycastVoxelData* data, CharacterRaycast* character) {
    if (!zox_valid(terrain)) {
        CharacterRaycast nearest = { .distance = FLT_MAX };
        zox_each_begin(Character3);
            const ChunkEntities candidates = {
                .value = (entity*) each_it.entities,
                .length = each_it.count
            };
            const CharacterRaycast hit = raycast_character(world, origin, normal, caster, &candidates);
            if (zox_valid(hit.e) && hit.distance < nearest.distance) {
                nearest = hit;
            }
        zox_each_end();
        if (zox_valid(nearest.e) && nearest.distance <= length) {
            *character = nearest;
            data->chunk = nearest.e;
            data->hit = nearest.point;
            return rayhit_character;
        }
        return rayhit_none;
    }
    const entity realm = zox_get_parent(world, terrain);
    if (!zox_valid(realm)) {
        return rayhit_none;
    }
    const BlockLinks* voxels = zox_get(realm, BlockLinks);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const float block_scale = zox_getv(terrain, BlockScale);
    const byte terrain_depth = zox_getv(terrain, NodeDepth);
    const int3 size = int3_single(octree_size(terrain_depth));
    return raycast_voxel_node(world, caster, voxels, chunks, int3_zero, float3_zero, terrain_depth, size, 0,
        origin, normal, int3_zero, block_scale, length, data, character);
}
