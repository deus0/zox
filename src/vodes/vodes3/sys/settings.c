
// Block Res changed: every chunk's block voxes drawn at it, those with a model of their own given one at it; damaged
//  ones' gaps (as many as their model's voxels) gone till hit again
static void vodes_depth_refresh(ecs* world) {
    zox_each_add(BlocksSpawned, UpdateVodesLod);
    vodes_unique_again(world);
    zox_each_begin(VoxGaps);
        zox_remove(zox_get_parent(world, e), Invisible);
        zox_delete(e);
    zox_each_end();
}

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void vodes_settings_on_dirty(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingByte)) {
            byte value = zox_getv(e, SettingByte);
            if (dbg_log) {
                zox_log("Float Setting [%s] Set [%f]", name->value, value);
            }
            if (zox_has(e, SettingBlockRes)) {
                vodes_depth_refresh(world);
            } else if (zox_has(e, SettingNoVodes)) {
                zox_disable_vodes = value;
            } else if (zox_has(e, SettingVoxCracks)) {
                block_vox_cracks = value;
            } else if (zox_has(e, SettingUniqueBlocks)) {
                vodes_unique_distance = value;
                vodes_unique_refresh(world);
            }
        }
    }
}

// spawned under the settings entity (Settings Initialize), applied when one changes (an observer on Dirty)
void vodes_settings_events(ecs* world) {
    zox_on_add(
        vodes_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
