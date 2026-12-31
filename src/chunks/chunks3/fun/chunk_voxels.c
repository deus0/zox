// A chunk's voxels as the blocks they are (0 air): the one place they're read and written, so what a tree holds of a
//  block is known here alone (doc/plans/unlimited_blocks.md). Under its VoxelNodeLock (fun/locks.c), tree and list both
//  - a node holds a place in its chunk's list (ChunkBlocks), a byte; the list has the block of each kind, the first air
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
static inline entity chunk_block_at(chunk_voxels voxels, byte place) {
    return !voxels.blocks ? place : place < voxels.blocks->length ? voxels.blocks->value[place] : 0;
}

// the block a node of its tree is, an open one's its commonest child's (a coarse lod's)
static inline entity chunk_block_of(chunk_voxels voxels, VoxelNode node) {
    return chunk_block_at(voxels, octree_value(node));
}

// air outside it, or without a tree
static inline entity chunk_voxel(chunk_voxels voxels, byte depth, byte3 position) {
    return chunk_block_of(voxels, get_VoxelNode(voxels.tree, depth, position));
}

// marks the places its voxels have
static inline void chunk_places_used(VoxelNode node, byte* used) {
    if (!octree_is_open(node)) {
        used[octree_value(node)] = 1;
        return;
    }
    if (octree_has_voxels(node)) {
        const byte* voxels = &octree_voxels_at(node)->voxels[0][0];
        for (byte i = 0; i < octree_length * octree_length; i++) {
            used[voxels[i]] = 1;
        }
        return;
    }
    for (byte i = 0; i < octree_length; i++) {
        chunk_places_used(octree_child(node, i), used);
    }
}

// the kinds none of its voxels are go from its list, the rest close up and its tree's places with them
void chunk_blocks_clear_unused(chunk_voxels voxels) {
    optimize_VoxelNode(voxels.tree);    // an open node's is one of its voxels', not one from before an edit
    byte to[chunk_places_max] = { 0 };
    chunk_places_used(*voxels.tree, to);
    to[0] = 0;
    int kept = 1;
    for (int place = 1; place < voxels.blocks->length; place++) {
        if (to[place]) {
            voxels.blocks->value[kept] = voxels.blocks->value[place];
            to[place] = kept++;
        }
    }
    octree_map_values(voxels.tree, to);
    resize_ChunkBlocks(voxels.blocks, kept);
}

// a block's place in its list, -1 if it isn't there
static inline int chunk_block_find(chunk_voxels voxels, entity block) {
    for (int place = 0; place < voxels.blocks->length; place++) {
        if (voxels.blocks->value[place] == block) {
            return place;
        }
    }
    return -1;
}

// the same, added at its end if it isn't there: -1 if there's no place left for its kind
static inline int chunk_block_place(chunk_voxels voxels, entity block) {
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

// 1 if it's set, 0 with no place left for its kind
//  - clean: what's opened on the way to it is air (a generator going over a coarser lod's), else what it was
static inline byte set_chunk_voxel(chunk_voxels voxels, byte depth, byte3 position, entity block, byte clean) {
    const int place = chunk_block_place(voxels, block);
    return place >= 0 && (clean ? set_clean_VoxelNode(voxels.tree, depth, position, place) :
        set_VoxelNode(voxels.tree, depth, position, place));
}

// are there places for all of these kinds: asked before an item's taken to be placed (items/fun/multi_block.c)
byte chunk_takes_blocks(chunk_voxels voxels, const entity* blocks, int count) {
    if (!voxels.tree || !voxels.blocks || voxels.blocks->length + count <= chunk_places_max) {
        return 1;
    }
    byte used[chunk_places_max] = { 1 };
    chunk_places_used(*voxels.tree, used);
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
static inline entity chunk_voxel_beside(chunk_voxels voxels, const chunk_voxels* beside, byte direction, byte3 position, byte depth) {
    const int length = octree_size(depth);
    const int3 p = move_position(byte3_to_int3(position), direction);
    const byte out = p.x < 0 || p.y < 0 || p.z < 0 || p.x >= length || p.y >= length || p.z >= length;
    return chunk_voxel(out ? beside[direction] : voxels, depth,
        (byte3) { (p.x + length) % length, (p.y + length) % length, (p.z + length) % length });
}

// A grid that mixes chunks has a list of its own (kinds, as a chunk's: air first), its cells places in it, two bytes each: 27 full
//  chunks hold more than a byte's
//  - a block's place there, added at its end if it isn't in it: air without memory
static inline ushort grid_block_place(ChunkBlocks* kinds, entity block) {
    for (int place = 0; place < kinds->length; place++) {
        if (kinds->value[place] == block) {
            return place;
        }
    }
    return add_to_ChunkBlocks(kinds, block) ? kinds->length - 1 : 0;
}

// the grid's place of each of a chunk's, chunk_places_max of them
static inline void grid_places_of(chunk_voxels voxels, ChunkBlocks* kinds, ushort* places) {
    memset(places, 0, chunk_places_max * sizeof(ushort));
    if (!voxels.blocks && !kinds->length) {     // a bare tree's: each its value, at once
        resize_ChunkBlocks(kinds, chunk_places_max);
        for (int place = 0; place < kinds->length; place++) {
            kinds->value[place] = place;
        }
    }
    if (!kinds->length && !add_to_ChunkBlocks(kinds, 0)) {
        return;
    }
    const int length = voxels.blocks ? voxels.blocks->length : chunk_places_max;
    for (int place = 1; place < length; place++) {
        const entity block = chunk_block_at(voxels, place);
        places[place] = place < kinds->length && kinds->value[place] == block ? place : grid_block_place(kinds, block);
    }
}

// its voxels at depth into a grid, from origin in it, length cells a side (octree_fill_grid_stop: no deeper than stop, cells
//  past the grid skipped)
static inline void chunk_voxels_fill(chunk_voxels voxels, byte depth, byte stop, int3 origin, ushort* grid, int length,
    ChunkBlocks* kinds)
{
    ushort places[chunk_places_max];
    grid_places_of(voxels, kinds, places);
    octree_fill_grid_stop(*voxels.tree, 0, depth, int3_zero, origin,
        grid, places, length, 0, stop);
}

// is a node air: the first place is, so it asks no list (an unlocked look, a list moves as it grows)
static inline byte chunk_node_is_air(VoxelNode node) {
    return !octree_value(node);
}

// is it one node of air, or not there
static inline byte chunk_is_air(chunk_voxels voxels) {
    return !voxels.tree || (chunk_node_is_air(*voxels.tree) && !octree_is_open(*voxels.tree));
}

// a system's row's, as zox_sys_i and zox_sys_o: after its zox_sys_in or zox_sys_out(VoxelNode) and (ChunkBlocks), that one an
//  optional term
#define zox_sys_voxels(name)\
    const chunk_voxels name = { (VoxelNode*) &VoxelNode_[i], ChunkBlocks_ ? (ChunkBlocks*) &ChunkBlocks_[i] : NULL }
