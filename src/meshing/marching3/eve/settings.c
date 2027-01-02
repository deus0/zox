// Smooth Models, an option under GPU Meshing: the menu shows it while that's on, and off it does nothing (vox_lod_mesh_prefab)
//  - models made while it's on have a marching mesh, those there keep theirs, as with GPU Meshing
void marching_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity gpu_meshing = it->entities[i];
        const entity e = spawn_setting_byte(world, zox_get_parent(world, gpu_meshing), "Smooth Models", zox_marching_models);
        setting_tags(world, e, zox_id(SettingTabVideo), zox_id(SettingMarchingModels));
        zox_set_link(world, e, SettingGroupLink, gpu_meshing);
    }
}

void marching_setting_event(iter* it) {
    zox_sys_begin();
    zox_sys_in(SettingByte);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(SettingByte, on);
        zox_marching_models = on->value;
    }
}

// --smooth-models: on from the start, before a realm makes its models
static void marching_launch_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "marching3"), argv)) {
            zox_marching_models = 1;
            zox_settings_set_by_args("Smooth Models");
        }
    }
}
