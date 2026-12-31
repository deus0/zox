static void gpu_dispose_vox_gpu_event(iter* it) {
    zox_sys_world();
    gpu_dispose_vox_gpu(world);
}

static void gpu_restore_vox_gpu_event(iter* it) {
    zox_sys_world();
    gpu_restore_vox_gpu(world);
}

// a chunk linked to a neighbour or lost one (its ChunkNeighbors set): its meshes may predate it, rebuilt against its
//  neighbours now
void chunk_neighbors_changed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        chunk_meshes_rebuild(world, it->entities[i]);
    }
}

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void chunks3_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingByte) && zox_has(e, SettingGpuMeshing)) {
            zox_chunks3_gpu_meshing = zox_getv(e, SettingByte);
        } else if (zox_has(e, SettingByte) && zox_has(e, SettingGreedyMeshing)) {
            zox_greedy_mesh = zox_getv(e, SettingByte);
            voxel_meshes_refresh(world, zox_id(VoxLodMesh));
        }
    }
}

static void chunks3_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        chunks3_settings(world, it->entities[i]);
    }
}

void chunks3_settings_events(ecs* world) {
    zox_on_add(chunks3_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        chunks3_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}

void zox_events_meshing3(ecs* world) {
    zox_on_add(gpu_dispose_vox_gpu_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_vox_gpu_event, [none] rendering.RenderingRestored);
    // a voxel its entity stops drawing: its chunk draws it again (fun/drawn.c)
    zox_observer(voxel_drawn_removed, EcsOnRemove, [in] blocks.VoxelLocalPosition, [none] meshing3.VoxelDrawn);
    zox_observer(chunk_neighbors_changed_event, EcsOnSet, [in] chunks3.ChunkNeighbors, [none] chunks3.Chunk3);
    chunks3_settings_events(world);
}
