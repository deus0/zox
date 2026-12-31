// its settings, spawned under the settings entity (Settings Initialize)
//  - GPU Meshing: chunks' solid and liquid meshes on the gpu (zox_chunks3_gpu_meshing, set/_.c): on by default
//    (--gpu_meshing, --cpu_meshing); a chunk mesh takes it when it spawns, so a change shows on chunks
//    loaded after (a new game, a restart), the ones loaded keep theirs (cpu and gpu meshes draw side by side)
//  - Greedy Meshing: vox models' faces merged where they draw the same (zox_greedy_mesh, fun/greedy.c), on by default
//    (--greedy_meshing, --no_greedy_meshing); a change builds them again
void chunks3_settings(ecs* world, entity e) {
    setting_tags(world, spawn_setting_byte(world, e, "GPU Meshing", zox_chunks3_gpu_meshing), zox_id(SettingTabVideo), zox_id(SettingGpuMeshing));
    setting_tags(world, spawn_setting_byte(world, e, "Greedy Meshing", zox_greedy_mesh), zox_id(SettingTabVideo), zox_id(SettingGreedyMeshing));
}
