// a model's box of what its light needs, a voxel rgba: how its surface faces there, and how much sky it sees (0 air, 1 within)
zoxc_guint(LightVolumeGPULink);
zoxc_float4(LightVolumePlace);   // how far its first corner is from its meshes' middle (xyz, added), how big a voxel is

void on_destroyed_LightVolumeGPULink(iter* it) {
    zox_sys_begin();
    zox_sys_out(LightVolumeGPULink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(LightVolumeGPULink, volume);
        if (volume->value) {
            zox_gpu_dispose_texture3(volume->value);
            volume->value = 0;
        }
    }
}

// what's drawn asks for its model's box, once since its voxels changed (lights/studio/sys/light_volume.c makes it); what it has of it now
static inline guint light_volume_ask(ecs* world, entity model) {
    if (!zox_valid(model) || !zox_has(model, LightVolumeGPULink)) {
        return 0;
    }
    if (!zox_has(model, LightVolumeAsked)) {
        zox_add(model, LightVolumeAsked);
    }
    return zox_getv(model, LightVolumeGPULink);
}
