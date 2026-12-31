// Lights for gpu meshing (meshing3/fun/gpu_mesh.c, doc/features/gpu_meshing.md)
//  - the shader reads smooth lighting's grid (fun/smooth_grid.c): a chunk's voxels and lights with a voxel of border
//      from its 26 neighbours; a coarse light is the area-weighted mean of its air touching voxel surfaces
//  - tst gpu_mesh_lights checks the gpu's corner lights against smooth_face_lights

// what a block is to the shader (gpu_mesh_block), 0 air and one that's deleted
static inline uint gpu_mesh_block_of(ecs* world, entity block) {
    return !zox_valid(block) ? 0 : gpu_mesh_block(block_material_of(world, block), block_glow_of(world, block),
        block_level_of(world, block) % zox_water_level_source, block_solidity_of(world, block), block_tile_of(world, block));
}

// a grid packed for the gpu (voxel_grid_pack), what each of its blocks is asked once
static inline void gpu_mesh_pack(ecs* world, GridVoxels* packed, const smooth_grid* grid, uint cells) {
    uint blocks[grid->kinds.length + 1];
    for (int place = 0; place < grid->kinds.length; place++) {
        blocks[place] = gpu_mesh_block_of(world, grid->kinds.value[place]);
    }
    voxel_grid_pack(packed, grid->voxels, blocks, grid->kinds.length, cells, &grid->borders);
}
