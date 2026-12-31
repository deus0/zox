// a node and all below it out of a chunk's file, *read 0 if it ends too soon
//  - depth is how much deeper the file may go: a damaged file whose has_children bytes are all 1 would recurse until the
//    stack runs out, at depth 0 it is refused
static VoxelNode read_voxel_node(FILE* in, const byte* to, byte depth, byte* read) {
    // its place in the file's list, and if it has children
    byte saved[2] = { 0, 0 };
    if (fread(saved, sizeof(byte), 2, in) != 2) {
        zox_log("[read_voxel_node] read error.");
        *read = 0;
        return octree_leaf(0);
    }
    if (saved[1] && !depth) {
        zox_loge("[read_voxel_node] depth limit reached, the file is damaged.");
        *read = 0;
        return octree_leaf(0);
    }
    const byte value = to[saved[0]];
    if (!saved[1]) {
        return octree_leaf(value);
    }
    VoxelNode kids[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        kids[i] = *read ? read_voxel_node(in, to, depth - 1, read) : octree_leaf(0);
    }
    return octree_join(kids, value);
}

// a tree from a file, each value the one to says for it, left as it was if it can't be read
static byte load_voxel_values(FILE* in, VoxelNode* tree, const byte* to, byte depth) {
    byte read = 1;
    VoxelNode node = read_voxel_node(in, to, depth, &read);
    if (!read) {
        collapse_VoxelNode(&node);
        return 0;
    }
    collapse_VoxelNode(tree);
    *tree = node;
    return 1;
}

// a tree alone, a model's
byte load_voxel_node(FILE* in, VoxelNode* tree, byte depth) {
    byte to[chunk_places_max];
    for (int value = 0; value < chunk_places_max; value++) {
        to[value] = value;
    }
    return load_voxel_values(in, tree, to, depth);
}

// a chunk's list and its tree (io/fun/list.c)
byte load_chunk_voxels(ecs* world, FILE* in, chunk_voxels voxels, const BlockLinks* blocks, byte depth) {
    byte to[chunk_places_max] = { 0 };
    return load_chunk_list(world, in, voxels, blocks, to) && load_voxel_values(in, voxels.tree, to, depth);
}

// returns 1 if loaded, 0 too if its tree is deeper than depth
byte load_chunk(
    ecs* world,
    entity savegame,
    int3 position,
    byte depth,
    chunk_voxels voxels,
    BlockDatas* datas,
    ActiveOctree* actives)
{
    char filename[128];
    get_chunk_filename(filename, position);
    // sprintf(filename, "chunk_%i_%i_%i.dat", position.x, position.y, position.z);
    const FolderPath* game_path = zox_get(savegame, FolderPath);
    // a realm without a folder has nothing saved (it read files beside the binary)
    if (game_path && !game_path->value[0]) {
        return 0;
    }
    if (!game_path) {
        zox_loge("[load_chunk] Invalid FolderPath [%s]",
            zox_getn(savegame));
        return 0;
    }
    char* path = join_path(game_path->value, filename);
    if (!path) {
        zox_loge("[load_chunk] join_path failed [%s] folder=[%s] filename=[%s]",
            zox_getn(savegame),
            game_path->value,
            filename);
        return 0;
    }
    if (!file_exists(path)) {
        free(path);
        return 0;
    }
    // check if file exist
    FILE* file = fopen(path, "rb");
    if (!file) {
        zox_loge("Failed to open filepath [%s]", path);
        free(path);
        return 0;
    }
    // zox_log("Loading chunk from file: %s", path);
    // write_lock_VoxelNode(node);
    if (voxels.blocks) {
        resize_ChunkBlocks(voxels.blocks, 0);   // its tree is read whole
    }
    byte success = load_chunk_voxels(world, file, voxels, zox_get(savegame, BlockLinks), depth) && load_chunk_sections(file, datas, actives);
    // write_unlock_VoxelNode(node);
    if (fclose(file) != 0) {
        zox_loge("Failed to close file: %s", path);
    }
    free(path);
    return success;
}

// NOTE: If Loading Chunk has linked minivoxes, this will destroy them
// WARNING: No longer supported RELOADING due to this - Assumes empty chunk
// TODO: Load at a LOD Level
//      - Initialize just flags as Saved
//      - We can then grab the file contents at higher depths when LOD updates
void chunk3_load_system(iter* it) {
    byte dbg_log = 0;
    zox_sys_on_begin();
    zox_sys_world();    // used when closing possible nodes
    zox_sys_begin();
    zox_sys_in(ChunkPosition);
    zox_sys_in(ChunkSize);
    zox_sys_out(NodeDepth);
    zox_sys_out(VoxelNode);
    zox_sys_out(ChunkBlocks);
    zox_sys_out(BlockDatas);
    zox_sys_out(ActiveOctree);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChunkPosition, position);
        zox_sys_i(ChunkSize, size);
        zox_sys_voxels(voxels);
        zox_sys_o(NodeDepth, depth);
        zox_sys_o(BlockDatas, datas);
        zox_sys_o(ActiveOctree, actives);
        entity terrain = zox_get_parent(world, e);
#ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("[Chunk3LoadSystem] Invalid Terrain");
            continue;
        }
#endif
        entity realm = zox_get_link(world, terrain, RealmLink);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("[Chunk3LoadSystem] [%s] Invalid [realm] on %s",
                zox_getn(e),
                zox_getn(terrain));
            continue;
        }
        if (!zox_has(realm, FolderPath)) {
            zox_logw("[Chunk3LoadSystem] Realm [%s] has no FolderPath",
                zox_getn(realm));
            continue;
        }
#endif
        // its octree locked while loaded into, readers can run alongside (thread_safety.md)
        spinlock* write_lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(write_lock);
        const byte tree_depth = octree_size_depth(size->value.x);
        const byte loaded = load_chunk(
            world,
            realm,
            position->value,
            tree_depth,
            voxels,
            datas,
            actives);
        zox_octree_lock_end(write_lock);
        if (loaded) {
            depth->value = tree_depth;
            zox_add(e, Loaded);     // its generate steps: only its light (lights3/sys/generated.c)
            zox_add(e, VoxelNodeDirty);
            if (dbg_log) {
                zox_log("Loaded Chunk [%s] with Depth [%i]",
                    zox_sys_e_name,
                    depth->value);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk3_load_system);
