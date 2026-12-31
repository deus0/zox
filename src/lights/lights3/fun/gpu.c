// Lights for gpu meshing (meshing3/fun/gpu_mesh.c, doc/features/gpu_meshing.md)
//  - the shader reads smooth lighting's grid (fun/smooth_grid.c): a chunk's voxels and lights with a voxel of border
//      from its 26 neighbours; a coarse light is the area-weighted mean of its air touching voxel surfaces
//  - tst gpu_mesh_lights checks the gpu's corner lights against smooth_face_lights

// what a block is to the shader (gpu_mesh_block), 0 what a voxel past a realm's blocks is
static inline uint gpu_mesh_block_of(ecs* world, entity block) {
    return gpu_mesh_block(block_material_of(world, block), block_glow_of(world, block),
        block_level_of(world, block) % zox_water_level_source, block_solidity_of(world, block));
}

// a realm's blocks on the gpu (gpu_mesh_blocks_buffer), with its tilemap's uvs, 0 without memory
static inline guint gpu_mesh_realm_blocks(ecs* world, entity realm, const TilemapUVs* uvs) {
    const BlockLinks* links = zox_valid(realm) ? zox_get(realm, BlockLinks) : NULL;
    const int count = links ? links->length : 0;
    uint* blocks = malloc((count + 1) * sizeof(uint));
    if (!blocks) {
        return 0;
    }
    for (int i = 0; i <= count; i++) {
        blocks[i] = gpu_mesh_block_of(world, i < count ? links->value[i] : 0);
    }
    const guint buffer = gpu_mesh_blocks_buffer(blocks, count, uvs->value, uvs->length);
    free(blocks);
    return buffer;
}

// meshes a chunk on the gpu from its smooth grid (smooth_grid_fill at depth), the mesher's blocks set, lighting NULL leaves
//  it unlit
static inline void gpu_mesh_smooth_grid(GpuMesher* mesher, const smooth_grid* grid, byte depth, const GpuMeshLighting* lighting) {
    uint present = 0, lights_present = 0;
    for (byte i = 0; i < 27; i++) {
        present |= (uint) grid->voxels_present[i] << i;
        lights_present |= (uint) grid->present[i] << i;
    }
    GridVoxels voxels = { 0 };
    voxel_grid_pack(&voxels, grid->voxels, gpu_mesh_grid_bytes(depth), &grid->borders);
    if (voxels.value) {
        gpu_mesh_grid(mesher, voxels.value, grid->lights, depth, present, lights_present, lighting);
    }
    resize_GridVoxels(&voxels, 0);
}
