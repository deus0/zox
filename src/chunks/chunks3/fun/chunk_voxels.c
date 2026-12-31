// A chunk's voxels as its realm's blocks (BlockIndex, 0 air): the one place they're read and written, so what a tree holds of a
//  block is known here alone (doc/plans/unlimited_blocks.md). Under its VoxelNodeLock (fun/locks.c)
//  - a voxel: chunk_voxel, set_chunk_voxel; the node of one walking the tree: chunk_block_of
//  - a model's voxels are colours of its palette: getv_VoxelNode, set_VoxelNode (lint_style's rule `voxels` fails on them elsewhere)

// a chunk's, its tree NULL without one
static inline chunk_voxels chunk_voxels_of(ecs* world, entity chunk) {
    return (chunk_voxels) { zox_valid(chunk) && zox_has(chunk, VoxelNode) ? (VoxelNode*) zox_get(chunk, VoxelNode) : NULL };
}

// the block a node of its tree is, an open one's its commonest child's (a coarse lod's), air for no node
static inline ushort chunk_block_of(chunk_voxels voxels, const VoxelNode* node) {
    return node ? node->value : 0;
}

static inline ushort chunk_voxel(chunk_voxels voxels, byte depth, byte3 position) {
    return chunk_block_of(voxels, get_VoxelNode(voxels.tree, depth, position));
}

// 1 if it's set, 0 where a link is in the way
//  - clean: what's opened on the way to it is air (a generator going over a coarser lod's), else what it was
static inline byte set_chunk_voxel(chunk_voxels voxels, byte depth, byte3 position, ushort block, byte clean) {
    return clean ? set_clean_VoxelNode(voxels.tree, depth, position, block) :
        set_VoxelNode(voxels.tree, depth, position, block) != NULL;
}

// its 6 neighbours'
static inline void chunk_voxels_beside(ecs* world, const ChunkNeighbors* neighbors, chunk_voxels* beside) {
    for (byte i = 0; i < 6; i++) {
        beside[i] = chunk_voxels_of(world, neighbors->value[i]);
    }
}

// the voxel next to position in a direction, across into its neighbour; air where there's none
static inline ushort chunk_voxel_beside(chunk_voxels voxels, const chunk_voxels* beside, byte direction, byte3 position, byte depth) {
    const int length = octree_size(depth);
    const int3 p = move_position(byte3_to_int3(position), direction);
    const byte out = p.x < 0 || p.y < 0 || p.z < 0 || p.x >= length || p.y >= length || p.z >= length;
    return chunk_voxel(out ? beside[direction] : voxels, depth,
        (byte3) { (p.x + length) % length, (p.y + length) % length, (p.z + length) % length });
}

// its voxels at depth into a grid, from origin in it (octree_fill_grid_stop: no deeper than stop, cells past the grid
//  skipped): cell bytes each, length cells a side
static inline void chunk_voxels_fill(chunk_voxels voxels, byte depth, byte stop, int3 origin, void* grid, byte cell, int length) {
    octree_fill_grid_stop(voxels.tree, sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, depth, int3_zero, origin,
        grid, cell, length, 0, stop);
}

// is it one node of air, or not there
static inline byte chunk_is_air(chunk_voxels voxels) {
    return !voxels.tree || (!chunk_block_of(voxels, voxels.tree) && is_closed_VoxelNode(voxels.tree));
}

// a system's row's, as zox_sys_i and zox_sys_o: after its zox_sys_in or zox_sys_out(VoxelNode)
#define zox_sys_voxels(name)\
    const chunk_voxels name = { (VoxelNode*) &VoxelNode_[i] }
