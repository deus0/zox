// tst: smooth_models, Smooth Models is under GPU Meshing in the settings, and a model is made smooth only with both on
//  - run: bash bsh/tst.sh smooth_models
static byte tst_smooth_models_ready(ecs* world) {
    (void) world;
    return 1;
}

static void tst_smooth_models_check(ecs* world) {
    const byte smooth = zox_marching_models, gpu = zox_chunks3_gpu_meshing;
    const byte bare = !get_settings(world);
    const entity settings = bare ? zox_new() : get_settings(world);
    if (bare) {
        chunks3_settings(world, settings);
    }
    const entity setting = zox_get_child_by_id(world, settings, zox_id(SettingMarchingModels));
    const entity group = zox_get_child_by_id(world, settings, zox_id(SettingGpuMeshing));
    zox_tst_check(zox_valid(setting) && zox_valid(group) && zox_get_link(world, setting, SettingGroupLink) == group, "Smooth Models isn't under GPU Meshing");
    if (zox_valid(setting)) {
        zox_setv(setting, SettingByte, 1);
        zox_add(setting, Dirty);
    }
    const byte made = zox_vox_gpu_meshing;
    zox_chunks3_gpu_meshing = 1;
    zox_tst_check(zox_has(vox_lod_mesh_prefab(5), SmoothMesh), "both on, a model isn't made smooth");
    zox_tst_check(vox_lod_mesh_prefab(vox_gpu_depth_max + 1) == prefab_vox_mesh_smooth, "finer than the gpu's grids, a model isn't the cpu's");
    zox_vox_gpu_meshing = 0;
    zox_tst_check(vox_lod_mesh_prefab(5) == prefab_vox_mesh_smooth, "with no gpu a model isn't made smooth by the cpu");
    zox_vox_gpu_meshing = made;
    zox_chunks3_gpu_meshing = 0;
    zox_tst_check(!zox_has(vox_lod_mesh_prefab(5), SmoothMesh), "GPU Meshing off, a model is made smooth");
    zox_marching_models = smooth;
    zox_chunks3_gpu_meshing = gpu;
}
