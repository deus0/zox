typedef struct {
    void* ptr;
    byte value;         // a chunk's: its block's place in ChunkBlocks. A model's: its colour in its palette
    byte type;          // node_type_closed (0), or node_type_instance (255): ptr is an OctreeLink, not children
} VoxelNode;

zoxc_octree_linked(VoxelNode, 0);
zoxc(VoxelNodeLock, spinlock);
// the realm's number (BlockIndex) of each kind of block a chunk's voxels are, by place, the first air (fun/chunk_voxels.c)
zoxc_arrayd(ChunkBlocks, ushort);

zox_node_add_link(VoxelNode);
create_octree_optimizer(VoxelNode, 1);

// a chunk's voxels as they're passed round (fun/chunk_voxels.c): tree NULL for a chunk that isn't there, blocks NULL for a
//  tree without a list
typedef struct {
    VoxelNode* tree;
    ChunkBlocks* blocks;
} chunk_voxels;
