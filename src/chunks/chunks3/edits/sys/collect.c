// what's in a voxel now, as an edit
static ChunkEdit chunk_edit_of(ecs* world, entity chunk, const BlockLinks* blocks, byte3 position) {
    const byte depth = zox_getv(chunk, NodeDepth);
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_read_begin(lock);
    const ushort value = chunk_voxel(chunk_voxels_of(world, chunk), depth, position);
    byte length;
    const byte* data = get_block_data_bytes(zox_get(chunk, BlockDatas), position, &length);
    const ChunkEdit edit = { .block = value && value <= blocks->length ? blocks->value[value - 1] : 0, .position = position,
        .data = length ? data[0] : 0, .active = getv_ActiveOctree(zox_get(chunk, ActiveOctree), depth, position) };
    zox_octree_read_end(lock);
    return edit;
}

static byte chunk_edit_is_new(ecs* world, entity terrain, int3 place, const ChunkEdit* edit) {
    ChunkEdit last;
    return !terrain_edit_at(world, terrain, place, edit->position, &last) || last.block != edit->block || last.active != edit->active;
}

// the edits made in a chunk, to its terrain
//  - a voxel's: a player's, or what a hit broke. One a rule took away (a door's other half) only if it was placed: that's no longer there
//  - a switch's: as the block is now, unless that's known. So one that was heard of isn't said again
void chunk_edits_collect_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNodeQueue);
    zox_sys_out(BlockSwitches);
    zox_sys_in(ChunkPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelNodeQueue, queue);
        zox_sys_o(BlockSwitches, switches);
        zox_sys_i(ChunkPosition, place);
        if (!queue->count && !switches->length) {
            continue;
        }
        const entity terrain = zox_get_parent(world, e);
        const entity realm = zox_valid(terrain) && zox_has(terrain, EditsNew) ? zox_get_link(world, terrain, BlockManagerLink) : 0;
        const BlockLinks* blocks = zox_valid(realm) && zox_has(realm, BlockLinks) ? zox_get(realm, BlockLinks) : NULL;
        if (!blocks) {
            resize_BlockSwitches(switches, 0);
            continue;
        }
        EditsNew* news = zox_getm(terrain, EditsNew);
        for (int j = (int) queue->count - 1; j >= 0; j--) {     // as they were put in (sys/queue.c)
            const VoxelNodeUpdate* update = &queue->ptr[j];
            const byte rule = update->origin != zox_voxel_origin_player;
            if (update->state != zox_voxel_queue_post || (rule && (update->flowed || update->value))) {
                continue;
            }
            const NewEdit made = { .place = place->value, .rule = rule, .edit = { .position = update->position, .data = update->data,
                .placer = update->placer, .active = update->active,
                .block = update->value && update->value <= blocks->length ? blocks->value[update->value - 1] : 0 } };
            ChunkEdit last;
            if (!rule || (terrain_edit_at(world, terrain, place->value, update->position, &last) && last.block)) {
                add_to_EditsNew(news, made);
            }
        }
        for (int j = 0; j < switches->length; j++) {
            const NewEdit made = { .place = place->value, .edit = chunk_edit_of(world, e, blocks, switches->value[j]) };
            if (made.edit.block && chunk_edit_is_new(world, terrain, place->value, &made.edit)) {
                add_to_EditsNew(news, made);
            }
        }
        resize_BlockSwitches(switches, 0);
    }
    zox_sys_on_end();
} zoxd_system(chunk_edits_collect_system);
