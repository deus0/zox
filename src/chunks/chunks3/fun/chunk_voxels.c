// A chunk's voxels as its realm's blocks (BlockIndex, 0 air): the one place they're read and written, so what a tree holds of a
//  block is known here alone (doc/plans/unlimited_blocks.md). Under its VoxelNodeLock (fun/locks.c), tree and list both
//  - a node holds a place in its chunk's list (ChunkBlocks), a byte; the list has the realm's number of each kind, the first air
//  - no list (a bare tree, a model's): the node's value as it is
//  - a voxel: chunk_voxel, set_chunk_voxel; the node of one walking the tree: chunk_block_of
//  - a model's voxels are colours of its palette: getv_VoxelNode, set_VoxelNode (lint_style's rule `voxels` fails on them elsewhere)
#define chunk_places_max 256

// a chunk's, its tree NULL without one
static inline chunk_voxels chunk_voxels_of(ecs* world, entity chunk) {
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        return (chunk_voxels) { NULL };
    }
    return (chunk_voxels) { (VoxelNode*) zox_get(chunk, VoxelNode),
        zox_has(chunk, ChunkBlocks) ? (ChunkBlocks*) zox_get(chunk, ChunkBlocks) : NULL };
}

// the block at a place of its list, air past its end
static inline ushort chunk_block_at(chunk_voxels voxels, byte place) {
    return !voxels.blocks ? place : place < voxels.blocks->length ? voxels.blocks->value[place] : 0;
}

// the block a node of its tree is, an open one's its commonest child's (a coarse lod's), air for no node
static inline ushort chunk_block_of(chunk_voxels voxels, const VoxelNode* node) {
    return node ? chunk_block_at(voxels, node->value) : 0;
}

static inline ushort chunk_voxel(chunk_voxels voxels, byte depth, byte3 position) {
    return chunk_block_of(voxels, get_VoxelNode(voxels.tree, depth, position));
}

// marks the places its voxels have
static void chunk_places_used(const VoxelNode* node, byte* used) {
    const VoxelNode* kids = get_children_VoxelNode(node);
    if (!kids) {
        used[node->value] = 1;
    }
    for (byte i = 0; kids && i < octree_length; i++) {
        chunk_places_used(&kids[i], used);
    }
}

// each node's place to where it went
static void chunk_places_move(VoxelNode* node, const byte* to) {
    node->value = to[node->value];
    VoxelNode* kids = get_children_VoxelNode(node);
    for (byte i = 0; kids && i < octree_length; i++) {
        chunk_places_move(&kids[i], to);
    }
}

// the kinds none of its voxels are go from its list, the rest close up and its tree's places with them
void chunk_blocks_clear_unused(chunk_voxels voxels) {
    optimize_VoxelNode(voxels.tree);    // an open node's is one of its voxels', not one from before an edit
    byte to[chunk_places_max] = { 0 };
    chunk_places_used(voxels.tree, to);
    to[0] = 0;
    int kept = 1;
    for (int place = 1; place < voxels.blocks->length; place++) {
        if (to[place]) {
            voxels.blocks->value[kept] = voxels.blocks->value[place];
            to[place] = kept++;
        }
    }
    chunk_places_move(voxels.tree, to);
    resize_ChunkBlocks(voxels.blocks, kept);
}

// a block's place in its list, -1 if it isn't there
static inline int chunk_block_find(chunk_voxels voxels, ushort block) {
    for (int place = 0; place < voxels.blocks->length; place++) {
        if (voxels.blocks->value[place] == block) {
            return place;
        }
    }
    return -1;
}

// the same, added at its end if it isn't there: -1 if there's no place left for its kind
static inline int chunk_block_place(chunk_voxels voxels, ushort block) {
    if (!block || !voxels.blocks) {
        return block < chunk_places_max ? block : -1;
    }
    const int place = chunk_block_find(voxels, block);
    if (place >= 0) {
        return place;
    }
    if (voxels.blocks->length == chunk_places_max) {
        chunk_blocks_clear_unused(voxels);
    }
    if (voxels.blocks->length == chunk_places_max || (!voxels.blocks->length && !add_to_ChunkBlocks(voxels.blocks, 0)) ||
        !add_to_ChunkBlocks(voxels.blocks, block))
    {
        return -1;
    }
    return voxels.blocks->length - 1;
}

// 1 if it's set, 0 with no place left for its kind (or where a link is in the way)
//  - clean: what's opened on the way to it is air (a generator going over a coarser lod's), else what it was
static inline byte set_chunk_voxel(chunk_voxels voxels, byte depth, byte3 position, ushort block, byte clean) {
    const int place = chunk_block_place(voxels, block);
    return place >= 0 && (clean ? set_clean_VoxelNode(voxels.tree, depth, position, place) :
        set_VoxelNode(voxels.tree, depth, position, place) != NULL);
}

// are there places for all of these kinds: asked before an item's taken to be placed (items/fun/multi_block.c)
byte chunk_takes_blocks(chunk_voxels voxels, const ushort* blocks, int count) {
    if (!voxels.tree || !voxels.blocks || voxels.blocks->length + count <= chunk_places_max) {
        return 1;
    }
    byte used[chunk_places_max] = { 1 };
    chunk_places_used(voxels.tree, used);
    int left = chunk_places_max;
    for (int place = 0; place < voxels.blocks->length; place++) {
        left -= used[place];
    }
    for (int i = 0; i < count; i++) {
        const int place = chunk_block_find(voxels, blocks[i]);
        left -= place < 0 || !used[place];
    }
    return left >= 0;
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

// its voxels at depth into a grid, from origin in it, length cells a side (octree_fill_grid_stop: no deeper than stop, cells
//  past the grid skipped)
static inline void chunk_voxels_fill(chunk_voxels voxels, byte depth, byte stop, int3 origin, ushort* grid, int length) {
    ushort blocks[chunk_places_max] = { 0 };
    if (voxels.blocks && voxels.blocks->length) {
        memcpy(blocks, voxels.blocks->value, voxels.blocks->length * sizeof(ushort));
    }
    for (int place = 0; !voxels.blocks && place < chunk_places_max; place++) {
        blocks[place] = place;
    }
    octree_fill_grid_stop(voxels.tree, sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, depth, int3_zero, origin,
        grid, blocks, length, 0, stop);
}

// is a node air: the first place is, so it asks no list (an unlocked look, a list moves as it grows)
static inline byte chunk_node_is_air(const VoxelNode* node) {
    return !node->value;
}

// is it one node of air, or not there
static inline byte chunk_is_air(chunk_voxels voxels) {
    return !voxels.tree || (chunk_node_is_air(voxels.tree) && is_closed_VoxelNode(voxels.tree));
}

// a system's row's, as zox_sys_i and zox_sys_o: after its zox_sys_in or zox_sys_out(VoxelNode) and (ChunkBlocks), that one an
//  optional term
#define zox_sys_voxels(name)\
    const chunk_voxels name = { (VoxelNode*) &VoxelNode_[i], ChunkBlocks_ ? (ChunkBlocks*) &ChunkBlocks_[i] : NULL }
