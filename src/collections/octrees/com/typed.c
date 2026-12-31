// An octree type's functions: one line wrappers naming the generic functions (fun/), T another name for octree_node
//  - they take a tree's root, a component; a walk goes on by octree_child (fun/base.c)
//  - zox_octree_functions(T, default_value): every type's set, zoxc_octree (octree.c) calls it,
//      tests call it alone for a type without a component
//  - create_octree_optimizer(T, skip_air): only the types that need it

#define zox_octree_functions(T, default_value)\
static inline void create_##T(T* node) { *node = octree_leaf(default_value); }\
static inline void collapse_##T(T* node) { octree_collapse(node); }\
static inline void clone_##T(T* dst, const T* src) { *dst = octree_clone(*src); }\
/* dst takes all of it, src is a new one */\
static inline void move_##T(T* dst, T* src) { *dst = *src; create_##T(src); }\
\
/* get_: the node there or the closed one over it, air outside the tree */\
static inline T get_##T(const T* node, byte depth, byte3 position) { return get_octree(node, depth, position); }\
static inline byte getv_##T(const T* node, byte depth, byte3 position) {\
    return get_octree_value(node, depth, position);\
}\
/* 1 if it's set. set_: new children take their parent's value, set_clean_: new children are 0 */\
static inline byte set_##T(T* node, byte depth, byte3 position, byte value) {\
    return set_octree_value(node, depth, position, value, 1);\
}\
static inline byte set_clean_##T(T* node, byte depth, byte3 position, byte value) {\
    return set_octree_value(node, depth, position, value, 0);\
}\
\
static inline byte reduce_##T(T* node) { return reduce_octree_node(node); }\
static inline void optimize_by_max_##T(T* node) { octree_raise_to_max(node, 0); }\
static inline byte get_max_value_##T(const T* node) { return node ? octree_max_value(*node) : 0; }\
static inline byte is_in_##T(const T* node, byte value) { return node && is_in_octree(*node, value); }\
static inline byte3 get_bounds_##T(const T* node, byte depth) {\
    return node ? get_octree_bounds(*node, depth) : byte3_zero;\
}\
\
/* neighbours: the node beside pos in dir (0 -x, 1 +x, 2 -y, 3 +y, 4 -z, 5 +z), from neighbors[dir] past the edge, into\
    *beside; 0 with no neighbour there */\
static inline byte get_neighbor_##T(const T* root, const T** neighbors, byte dir, byte3 pos, byte depth, T* beside) {\
    return octree_get_adjacent(root, neighbors, dir, pos, depth, beside);\
}\
/* the value at position + offset, from the 27 trees around (OCTREE_INDEX), each under its lock */\
static inline byte getv_nearby_##T(const T** octrees, spinlock** locks, byte3 position, byte depth, sbyte3 offset,\
    byte oob_value)\
{\
    return octree_getv_nearby(octrees, locks, position, depth, offset, oob_value, 0);\
}\
/* as getv_nearby_, a node above the leaves gives its lit leaves' mean (lights read at a coarser lod) */\
static inline byte getv_nearby_max_##T(const T** octrees, spinlock** locks, byte3 position, byte depth,\
    sbyte3 offset, byte oob_value)\
{\
    return octree_getv_nearby(octrees, locks, position, depth, offset, oob_value, 1);\
}\
\
/* the face toward dir (as neighbours') the same at depth fine as at coarse (octree_face_same_at_depths) */\
static inline byte face_same_at_depths_##T(const T* node, byte coarse, byte fine, byte dir) {\
    return octree_face_same_at_depths(*node, 0, coarse, fine, dir / 2, dir & 1, 0);\
}\
static inline uint count_nodes_##T(const T* node) { return octree_count_nodes(*node); }\
static inline uint count_bytes_##T(const T* node) { return sizeof(T) + octree_count_bytes(*node); }\
static inline uint validate_##T(const T* node, byte depth) {\
    return node ? octree_validate(*node, 0, depth, byte3_zero, 0) : 0;\
}\
static inline void dump_##T(const T* node, byte depth) { octree_dump(*node, 0, depth, byte3_zero); }

// skip_air: air never wins the mode (voxels), 0 for plain values (lights, sides)
#define create_octree_optimizer(T, skip_air)\
static inline void optimize_##T(T* node) { optimize_octree_node(node, skip_air); }\
static inline byte optimize_reduce_##T(T* node) { return optimize_reduce_octree_node(node, skip_air); }
