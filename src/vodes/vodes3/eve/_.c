#include "block_health.c"
#include "fire.c"

// we should just add dirty hook to the settings entities

void vodes_settings_spawn(ecs* world, entity settings) {
    setting_tags(world, spawn_setting_byte(world, settings, "Vox Cracks", block_vox_cracks), zox_id(SettingTabVideo),
        zox_id(SettingVoxCracks));
    setting_tags(world, spawn_setting_byte_slider(world, settings, "Unique Blocks", vodes_unique_distance,
        (byte2) { 0, vodes_unique_distance_max }), zox_id(SettingTabVideo),
        zox_id(SettingUniqueBlocks));
#ifdef zox_debug_settings
    setting_tags(world, spawn_setting_byte(world, settings, "No Vodes", zox_disable_vodes), zox_id(SettingTabDebug), zox_id(SettingNoVodes));
#endif
}

static void vodes_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        vodes_settings_spawn(world, it->entities[i]);
    }
}

void zox_events_vodes3(ecs* world) {
    zox_observer(vodes_distance_event, EcsOnSet, [in] rendering.RenderDistance);
    zox_on_add(
        vodes_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
    zox_on_add(vodes_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(block_fire_spawned_event, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
    zox_on_add(
        block_health_event,
        [in] stats.StatValue,
        [in] stats.StatValueMax,
        [none] stats.StatState,
        [none] core.Dirty,
    );
}
