// A SmoothMesh's voxels are its parent's (VoxLods), at its RenderDepth; a few ms a worker a frame as the voxels' own (vox_lod_mesh_build_system)
void marching_mesh_build_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(marching_mesh, zox_disable_process_skips ? 1000000 : zox_vox_mesh_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDepth);
    zox_sys_out(MeshIndicies);
    zox_sys_out(MeshVertices);
    zox_sys_out(MeshColors);
    for (int i = 0; i < it->count && !zox_sys_budget_spent(marching_mesh); i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, depth);
        zox_sys_o(MeshIndicies, indicies);
        zox_sys_o(MeshVertices, vertices);
        zox_sys_o(MeshColors, colors);
        zox_sys_budget_start(marching_mesh);
        const double began = get_time_ms();
        zox_remove(e, BuildMesh);
        const entity vox = zox_get_parent(world, e);
        if (zox_valid(vox) && zox_has(vox, VoxelNode) &&
            build_marching_mesh(world, vox, depth->value, zox_has(e, TransparentMesh) ? zox_block_material_liquid : zox_block_material_solid, indicies, vertices, colors))
        {
            zox_add(e, MeshDirty);
            zox_logv("[marching] [%s] depth [%i], [%i] points, [%i] triangles, %.1f ms", zox_getn(vox), depth->value, vertices->length,
                indicies->length / 3, get_time_ms() - began);
        }
        zox_sys_budget_end(marching_mesh);
    }
    zox_sys_on_end();
} zoxd_system(marching_mesh_build_system);
