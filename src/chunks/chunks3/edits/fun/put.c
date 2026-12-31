// whether a chunk can take edits: it's made, all of its voxels are there
byte chunk_takes_edits(ecs* world, entity terrain, entity chunk) {
    return zox_valid(chunk) && zox_has(chunk, VoxelNodeQueue) && zox_has(chunk, HeardSwitches) && !zox_has(chunk, Generating) &&
        !zox_has(chunk, Initialize) && !zox_has(chunk, PreInitialize) && zox_getv(chunk, NodeDepth) == zox_getv(terrain, NodeDepth);
}

// an edit put in its chunk, as what's there now differs from it. It drops nothing and isn't told on (zox_voxel_origin_net)
//  - a voxel by its queue, and what's switched a frame after that, by what switches it here (HeardSwitches): its light, its sound
//  - main thread: it writes the chunk
void chunk_put_edit(ecs* world, entity chunk, const ChunkEdit* edit) {
    if (edit->block && (!zox_valid(edit->block) || !zox_has(edit->block, BlockIndex))) {
        return;
    }
    const byte depth = zox_getv(chunk, NodeDepth);
    const ushort value = edit->block ? zox_getv(edit->block, BlockIndex) : 0;
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_read_begin(lock);
    const ushort is = chunk_voxel(chunk_voxels_of(world, chunk), depth, edit->position);
    const byte data = get_block_data(zox_get(chunk, BlockDatas), edit->position);
    const byte on = getv_ActiveOctree(zox_get(chunk, ActiveOctree), depth, edit->position);
    zox_octree_read_end(lock);
    if (is != value) {
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .position = edit->position, .value = value,
            .data = edit->data, .placer = edit->placer, .active = edit->active, .origin = zox_voxel_origin_net });
    } else if (value && data != edit->data) {   // the same kind, turned another way
        const byte bytes[] = { edit->data, edit->placer };
        zox_octree_lock_begin(lock);
        set_block_data_bytes(zox_getm(chunk, BlockDatas), edit->position, bytes, edit->placer ? 2 : edit->data != 0);
        zox_octree_lock_end(lock);
        zox_add(chunk, Edited);
        zox_add(chunk, SaveDirty);
    }
    // its other parts go with it: they're not switched by themselves
    if (value && !zox_has(edit->block, BlockFiller) && (is != value ? edit->active != 0 : (on != 0) != (edit->active != 0))) {
        add_to_HeardSwitches(zox_getm(chunk, HeardSwitches), (HeardSwitch) { edit->position, edit->active, 1 });
        zox_add(chunk, SwitchesHeard);
    }
}

// a place's edits put in its chunk: all of them if it's from the seed, or only what came while it wasn't there if it's from its file. That
//  one has the rest, and what flowed since with them
//  - 1 if some had waited: they're to be saved as they don't now
byte chunk_put_edits(ecs* world, entity chunk, ChunkEdits* edits) {
    const byte all = !zox_has(chunk, Loaded);
    byte waited = 0;
    for (int i = 0; i < edits->length; i++) {
        ChunkEdit* edit = &edits->value[i];
        const byte waits = edit->state & chunk_edit_waits;
        if (all || waits) {
            chunk_put_edit(world, chunk, edit);
        }
        if (waits) {
            edit->state = (edit->state & ~chunk_edit_waits) | chunk_edit_unsaved;
            waited = 1;
        }
    }
    return waited;
}
