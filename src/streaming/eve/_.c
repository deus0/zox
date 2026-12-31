// a setting changed (its Dirty; Near RD and Far RD as their slider is let go)
void streaming_settings_on_dirty(iter* it) {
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
            if (zox_has(e, SettingNoLods)) {
                disable_terrain_lods = value;
                streaming_restream(world);
            } else if (zox_has(e, SettingNearRD)) {
                terrain_lod_near = value;
                if (terrain_lod_near > terrain_lod_far) {
                    terrain_lod_far = terrain_lod_near;
                }
                streaming_restream(world);
            } else if (zox_has(e, SettingFarRD)) {
                terrain_lod_far = value;
                if (terrain_lod_far < terrain_lod_near) {
                    terrain_lod_near = terrain_lod_far;
                }
                streaming_restream(world);
            } else if (zox_has(e, SettingNoFrustums)) {
                disable_frustum_culling = value;
                zox_set_enabled(chunk_frustum_system, !disable_frustum_culling);
            }
        }
    }
}

static void streaming_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        streaming_settings(world, it->entities[i]);
    }
}

void zox_events_streaming(ecs* world) {
    zox_on_add(streaming_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        streaming_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}