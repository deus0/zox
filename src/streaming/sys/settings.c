// its settings, spawned under the settings entity (Settings Initialize)
void streaming_settings(ecs* world, entity e) {
    zox_add(setting_tags(world, spawn_setting_byte_slider(world, e, "Near RD", terrain_lod_near, (byte2) { terrain_lod_near_min, terrain_lod_near_max }), zox_id(SettingTabWorld), zox_id(SettingNearRD)), SettingOnRelease);
    zox_add(setting_tags(world, spawn_setting_byte_slider(world, e, "Far RD", terrain_lod_far, (byte2) { terrain_lod_far_min, terrain_lod_far_max }), zox_id(SettingTabWorld), zox_id(SettingFarRD)), SettingOnRelease);
#ifdef zox_debug_settings
    setting_tags(world, spawn_setting_byte(world, e, "No Lods", disable_terrain_lods), zox_id(SettingTabDebug), zox_id(SettingNoLods));
    setting_tags(world, spawn_setting_byte(world, e, "No Frustums", disable_frustum_culling), zox_id(SettingTabDebug), zox_id(SettingNoFrustums));
#endif
}

static void streaming_restream(ecs* world) {
    ecs_query_t* query = ecs_query(world, {
        .terms = { { zox_id(Streamer) } }
    });
    iter it = ecs_query_iter(world, query);
    while (ecs_query_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            streamer_restream(world, it.entities[i]);
        }
    }
    ecs_query_fini(query);
}
