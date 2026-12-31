// a chunk's emitters light their sides once its voxels are in, generated or loaded (GenerateEmitterLight, added with
//  its sunlight, src/terrains/voxel/sys/generated.c): a loaded chunk's glow stones were dark, only edits and towns lit them
void emitter_light_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNode);
    zox_sys_in(ChunkBlocks);
    zox_sys_in(NodeDepth);
    zox_sys_in(ChunkNeighbors);
    zox_sys_out(LightQueue);
    link_table emission = { 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_voxels(voxels);
        zox_sys_i(NodeDepth, depth);
        zox_sys_i(ChunkNeighbors, neighbors);
        zox_sys_o(LightQueue, light_queue);
        const entity realm = zox_get_link(world, e, BlockManagerLink);
        block_table(emission, realm, block_light_of);
        LightQueue* side_queues[6];
        fetch_neightbor_propogation_queues(world, neighbors, side_queues);
        const BlockDatas* datas = zox_has(e, BlockDatas) ? zox_get(e, BlockDatas) : NULL;
        emitters_light_chunk(voxels, datas, depth->value, &emission, light_queue, side_queues);
        zox_remove(e, GenerateEmitterLight);
    }
    zox_sys_on_end();
} zoxd_system(emitter_light_system);
