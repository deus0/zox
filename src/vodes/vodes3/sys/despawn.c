// streamed out (doc/design/blocks.md): a block vox lets go of its voxel at once (a vode no more) and fades out as its
//  chunk's child, deleted once hidden, as a broken block's cracks pop out (block_crack_break); loaded again first, it
//  turns back (vode_fade_back), its chunk deleted (a teleport) takes it at once
//  - the rest (world blocks, no fade) are deleted
static inline void vode_fade_out(ecs* world, entity e) {
    if (!zox_valid(e)) {
        zox_loge("failed to destroy voxel instance")
        return;
    }
    if (!zox_has(e, MeshFade)) {
        zox_delete(e);
        return;
    }
    // still fading in: out from there
    const float hidden = zox_has(e, MeshFading) ? zox_getv(e, MeshFade) : 0;
    mesh_fade_out(world, e);
    zox_setv(e, MeshFade, hidden);
    zox_setv(e, DestroyInTime, mesh_fade_time);
}

void destroy_vodes(ecs* world, VoxelLinks* links) {
    for (uint b = 0; links->value && b < links->value->size; b++) {
        for (const byte3_hashmap_pair* pair = links->value->data[b]; pair; pair = pair->next) {
            vode_fade_out(world, pair->value);
        }
    }
    dispose_VoxelLinks(links);
}

// NOTE: Destroys World Blocks when they are out of range: DespawnVodes, added as its distance changes (sys/lods.c)
void vodes_despawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world()
    zox_sys_begin()
    zox_sys_in(RenderDepth)
    zox_sys_out(VoxelLinks)
    // zox_sys_out(BlocksSpawned)
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, depth);
        zox_sys_o(VoxelLinks, links);
        // zox_sys_o(BlocksSpawned, spawned);
        /*if (!spawned->value) {
            continue;
        }*/
        /*if (voxels_dirty->value) {
            continue;
        }*/
        // only destroy if outside range
        entity terrain = zox_get_parent(world, e);
        byte terrain_depth = zox_getv(terrain, NodeDepth);
        byte in_spawn_zone = depth->value == terrain_depth; // depth->value <= block_vox_render_at_lod
        if (in_spawn_zone) {
            continue;
        }
        // locked while written, readers can run alongside (thread_safety.md)
        spinlock* write_lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(write_lock);
        destroy_vodes(world, links);
        zox_octree_lock_end(write_lock);
        zox_remove(e, BlocksSpawned);
        zox_remove(e, DespawnVodes);
        // spawned->value = 0;
    }
    zox_sys_on_end();
} zoxd_system(vodes_despawn_system);
