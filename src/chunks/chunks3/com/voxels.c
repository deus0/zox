typedef struct {
    void* ptr;
    ushort value;
    byte type;          // node_type_closed (0), or node_type_instance (255): ptr is an OctreeLink, not children
} VoxelNode;

zoxc_octree_linked(VoxelNode, 0);
zoxc(VoxelNodeLock, spinlock);

zox_node_add_link(VoxelNode);
create_octree_optimizer(VoxelNode, 1);

// a chunk's voxels as they're passed round (fun/chunk_voxels.c): tree NULL for a chunk that isn't there
typedef struct {
    VoxelNode* tree;
} chunk_voxels;
