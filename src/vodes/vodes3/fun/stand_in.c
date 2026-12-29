// a vox of a block's own model standing in for it (BlockStandIn), its chunk's meshes leaving its voxel out (VoxelDrawn,
//  meshing3 fun/drawn.c): a cracked block (block_health.c), one a player placed fading in (sys/block_placed.c)

// one of a prefab's in a voxel's place; 0 for a block with no model of its own (water, a textured block), the chunk
//  draws it
entity spawn_block_stand_in(ecs* world, entity prefab, entity meta, ushort block_index, byte3 position, float3 center,
    float block_scale)
{
    const entity model = zox_get_link(world, meta, ModelLink);
    if (!zox_valid(model) || !zox_has(model, VoxelNode) || !zox_has(model, NodeDepth)) {
        return 0;
    }
    const byte depth = zox_getv(model, NodeDepth);
    // its voxels the block's size over its model's (the model has no scale of its own)
    return spawn_block_vox(world, prefab, meta, model, block_index, depth, 0, position, center,
        block_scale / octree_size(depth));
}

// lit as the terrain lights its block's faces (colored3D_faces), relit as its chunk's lights change (relight_block_voxes)
static inline void light_block_stand_in(ecs* world, entity e, entity chunk, byte3 position, float3 center, float block_scale) {
    zox_link(world, e, MaterialLink, material_colored3D_faces);
    const FaceLights lights = block_crack_face_lights(world, chunk, position, center, block_scale);
    zox_set_data(e, FaceLights, lights);
}

// handed back to its chunk: under it till the chunk draws the block again (block_crack_handoff_system)
static inline void hand_back_block_stand_in(ecs* world, entity e) {
    zox_set(e, Busy, { 1 });
    zox_set(e, DestroyInTime, { 3 });   // if the chunk never meshes (it's gone)
}
