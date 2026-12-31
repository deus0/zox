#define octree_length 8
byte dbg_log_octree_errors = 1;

// A node of an octree, 8 bytes, every tree's (VoxelNode, LightOctree and the rest are names for it). Its lowest 2 bits say its
//  kind. Read and written by the functions of fun/ alone: a reader gets a node by value and asks it for a child (octree_child)
//
//  bit     63 ............... 16 | 15 ..... 8 | 7 ... 2 | 1 0
//  leaf    0                     | value      | 0       | 0 0    all of it is one value, all zeros is air
//  open    address of its octree_nodes                  | 0 1    eight nodes
//  voxels  address of its octree_voxels                 | 1 0    its last two levels, 4 x 4 x 4 voxels, a byte each
//  eight   address of 8 of those bytes                  | 1 1    2 x 2 x 2 voxels: handed to a reader, never stored
//
//  - an address from malloc is a multiple of 8, so its lowest bits are free. One of 32 bits (web) leaves the upper half 0
//  - 8 voxels fill all 8 bytes and can't say what they are, so the node over them says it for its eight eights
//  - eights that are alike all through are handed out as a leaf
typedef struct {
    uint64_t bits;
} octree_node;

enum { octree_kind_leaf, octree_kind_open, octree_kind_voxels, octree_kind_eight };

// what an open node points to. value: a coarse lod's, the commonest or the brightest below
typedef struct {
    octree_node nodes[octree_length];
    byte value;
} octree_nodes;

typedef struct {
    byte voxels[octree_length][octree_length];
    byte value;
} octree_voxels;

typedef struct {
    byte opposite;
    byte axis;
    byte side;
} SideInfo;

// NOTE: New ordering is XYZ instead of old ZYX
static const byte3 octree_positions[] = {
    {0,0,0},
    {1,0,0},
    {0,1,0},
    {1,1,0},
    {0,0,1},
    {1,0,1},
    {0,1,1},
    {1,1,1}
};

// NOTE: We now use XYZ ordering
static inline byte byte3_octree_array_index(byte3 position) {
    return  (position.x) |
            (position.y << 1) |
            (position.z << 2);
}

// Per direction: the opposite direction, and the face of the neighbor in that direction which touches us
//  - side is the neighbor's child side (side_child_indices), 0 = its negative face, 1 = its positive face
//  - i.e. the neighbor to our -x touches us with its +x face, so side 1
//  - was flipped (its far face), so lod and chunk border faces were culled by the wrong voxels (tst chunk_sides)
static const SideInfo side_infos[6] = {
    {1, 0, 1}, // -x: neighbor touches with its +x face
    {0, 0, 0}, // +x: neighbor touches with its -x face
    {3, 1, 1}, // -y
    {2, 1, 0}, // +y
    {5, 2, 1}, // -z
    {4, 2, 0}  // +z
};

static const byte3 side_offsets[6] = {
    {-1,0,0},
    { 1,0,0},
    {0,-1,0},
    {0, 1,0},
    {0,0,-1},
    {0,0, 1}
};
byte has_side_child_indices = 0;
byte side_child_indices[3][2][4];

static inline void init_side_child_indices() {
    if (has_side_child_indices) {
        return;
    }
    has_side_child_indices = 1;
    for (byte axis = 0; axis < 3; axis++) {
        for (byte side = 0; side < 2; side++) {
            byte index = 0;
            for (byte i = 0; i < 8; i++) {
                byte child_side = (i >> axis) & 1;
                if (child_side == side) {
                    side_child_indices[axis][side][index++] = i;
                }
            }
        }
    }
}
