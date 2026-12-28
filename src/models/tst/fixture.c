// a model to test with, made here: a file of a game's isn't in another game
//  - a solid ball 16 voxels across at most, voxel 1 its core (9 across) and voxel 2 the band round it, out to a radius
//  - its lods (NULL: not asked for) have no meshes till they get a BuildMesh or materials (set_vox_lods_materials)
entity zox_tst_model_ball(ecs* world, const char* name, float radius, color_rgb core, color_rgb band, ModelLods* lods) {
    const byte depth = 4;
    const int length = octree_size(depth);
    const entity model = spawn_vox_lods(world, 0, name, depth, lods);
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    const float c = (length - 1) * 0.5f;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const float d = float3_length((float3) { x - c, y - c, z - c });
        set_VoxelNode(voxels, depth, (byte3) { x, y, z }, d <= 4.5f ? 1 : (d <= radius ? 2 : 0));
    }
    optimize_reduce_VoxelNode(voxels);
    ColorRGBs* colors = zox_getm(model, ColorRGBs);
    resize_ColorRGBs(colors, 2);
    colors->value[0] = core;
    colors->value[1] = band;
    return model;
}
