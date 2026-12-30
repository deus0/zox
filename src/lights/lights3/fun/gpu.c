// Lights for gpu meshing (meshing3/fun/gpu_mesh.c, doc/features/gpu_meshing.md)
//  - the shader reads smooth lighting's grid (fun/smooth_grid.c): a chunk's voxels and lights with a voxel of border
//      from its 26 neighbours; a coarse light is the area-weighted mean of its air touching voxel surfaces
//  - tst gpu_mesh_lights checks the gpu's corner lights against smooth_face_lights

// gpu meshing's lighting from smooth lighting's: darklight, sunlight and which voxels stop light
//  - solidity: its realm's block_solidity_of, the shader's 255 of them
static inline GpuMeshLighting gpu_mesh_lighting(link_table* solidity) {
    GpuMeshLighting lighting = { .darklight = darklight, .sunlight = sunlight };
    for (int i = 0; i < 255; i++) {
        const byte stops = link_table_get(solidity, i + 1);
        if (stops) {
            lighting.solid[i >> 5] |= 1u << (i & 31);
        }
        if (stops == light_solidity_open) {   // a door's parts (smooth_is_seal)
            lighting.seals[i >> 5] |= 1u << (i & 31);
        }
    }
    return lighting;
}

// meshes a chunk on the gpu from its smooth grid (smooth_grid_fill at depth), lighting NULL leaves it unlit
static inline void gpu_mesh_smooth_grid(GpuMesher* mesher, const smooth_grid* grid, byte depth, const GpuMeshLighting* lighting) {
    uint present = 0, lights_present = 0;
    for (byte i = 0; i < 27; i++) {
        present |= (uint) grid->voxels_present[i] << i;
        lights_present |= (uint) grid->present[i] << i;
    }
    const uint cells = gpu_mesh_grid_bytes(depth);
    byte* voxels = malloc(cells);
    if (!voxels) {
        return;
    }
    voxel_grid_pack(voxels, grid->voxels, cells);
    gpu_mesh_grid(mesher, voxels, grid->lights, depth, present, lights_present, lighting);
    free(voxels);
}
