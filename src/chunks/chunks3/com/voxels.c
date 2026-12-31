// a chunk's: a voxel's value is its block's place in ChunkBlocks. A model's: its colour in its palette
typedef octree_node VoxelNode;

zoxc_octree(VoxelNode, 0);
zoxc(VoxelNodeLock, spinlock);
// the realm's number (BlockIndex) of each kind of block a chunk's voxels are, by place, the first air (fun/chunk_voxels.c)
zoxc_arrayd(ChunkBlocks, ushort);
// the entity of each of a chunk's voxels that has one, by its place (fun/voxel_links.c)
zoxc_hashmap(VoxelLinks, byte3);

create_octree_optimizer(VoxelNode, 1);

// a chunk's voxels as they're passed round (fun/chunk_voxels.c): tree NULL for a chunk that isn't there, blocks NULL for a
//  tree without a list
typedef struct {
    VoxelNode* tree;
    ChunkBlocks* blocks;
} chunk_voxels;
