// a node and all below it, 0 if it's all written
static byte write_voxel_node(FILE* out, VoxelNode node) {
    // its place in the chunk's list, and if it has children
    const byte saved[2] = { octree_value(node), octree_is_open(node) };
    if (fwrite(saved, sizeof(byte), 2, out) != 2) {
        zox_loge("[write_voxel_node] Failed to write a node.");
        return 1;
    }
    byte result = 0;
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        result |= write_voxel_node(out, octree_child(node, i));
    }
    return result;
}

// a tree alone, a model's: 0 if it's all written
byte save_voxel_node(FILE* out, const VoxelNode* tree) {
    return !tree || write_voxel_node(out, *tree);
}

// a chunk's list (io/fun/list.c) and its tree, 0 if they are all written
byte save_chunk_voxels(ecs* world, FILE* out, chunk_voxels voxels, const BlockLinks* blocks) {
    return !voxels.tree || !save_chunk_list(world, out, voxels.blocks, blocks) || write_voxel_node(out, *voxels.tree);
}

void chunk3_save_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNode);
    zox_sys_in(ChunkBlocks);
    zox_sys_in(ChunkPosition);
    zox_sys_out(VoxelNodeLock);
    zox_sys_in(BlockDatas);
    zox_sys_in(ActiveOctree);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_voxels(voxels);
        zox_sys_i(ChunkPosition, position);
        zox_sys_o(VoxelNodeLock, lock);
        zox_sys_i(BlockDatas, datas);
        zox_sys_i(ActiveOctree, actives);
        // later add id/int3 there
        entity terrain = zox_get_parent(world, e);
#ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("[Chunk3SaveSystem] Invalid Terrain");
            continue;
        }
#endif
        entity realm = zox_get_parent(world, terrain);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("[Chunk3SaveSystem] Invalid Realm");
            continue;
        }
#endif
        char filename[128];
        get_chunk_filename(filename, position->value);
        const FolderPath* game_path = zox_get(realm, FolderPath);
        // a realm without a folder isn't saved (it wrote beside the binary)
        if (!game_path || !game_path->value[0]) {
            continue;
        }
        char* path = join_path(game_path->value, filename);
        FILE* file = zox_file_begin(path);
        if (file == NULL) {
            zox_loge("Error saving [%s]", path);
            free(path);
            continue;
        }
        spin_lock_read(&lock->value);
        save_chunk_voxels(world, file, voxels, zox_get(realm, BlockLinks));
        save_chunk_sections(file, datas, actives);
        spin_unlock_read(&lock->value);
        zox_file_end(file, path);
        free(path);
    }
    zox_sys_on_end();
} zoxd_system(chunk3_save_system);

// a chunk whose block data changed without a voxel's (a door toggled, terrain_set_active): saved once, SaveDirty
//  taken off (chunk3_save_system saves only with ChunkUpdate, which rebuilds its mesh and block voxes)
void chunk3_save_dirty_system(iter* it) {
    zox_sys_on_begin();
    chunk3_save_system(it);
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], SaveDirty);
    }
    zox_sys_on_end();
} zoxd_system(chunk3_save_dirty_system);
