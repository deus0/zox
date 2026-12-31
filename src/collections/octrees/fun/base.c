// Octree Node Basics
//  - reading: octree_value, octree_is_open, octree_child, a node by value. Going down a tree:
//      for (byte i = 0; octree_is_open(node) && i < octree_length; i++) { walk(octree_child(node, i)); }
//  - building one from below: octree_leaf, octree_join
//  - a pointer to a node is its root, or in fun/ alone one being written (octree_child_at)
//  - what a voxel holds (a door, a block model) isn't in here: chunks3 VoxelLinks

// a closed node's first value: octree_node node = octree_leaf_init(1), zox_set(e, VoxelNode, octree_leaf_init(1)); 0 is all zeros
#define octree_leaf_init(value) { (uint64_t) (value) << 8 }

static inline octree_node octree_leaf(byte value) {
    return (octree_node) octree_leaf_init(value);
}

static inline byte octree_kind(octree_node node) {
    return node.bits & 3;
}

static inline void* octree_address(octree_node node) {
    return (void*) (uintptr_t) (node.bits & ~(uint64_t) 3);
}

static inline octree_node octree_pointing(const void* address, byte kind) {
    return (octree_node) { (uint64_t) (uintptr_t) address | kind };
}

static inline byte octree_is_open(octree_node node) {
    return octree_kind(node) != octree_kind_leaf;
}

// the commonest of 8 values, the first of those as common
//  - skip_air: air only wins alone, so a coarse lod of something thin still shows
static inline byte octree_commonest(const byte* values, byte skip_air) {
    const uint64_t ones = 0x0101010101010101ull, low = 0x7f7f7f7f7f7f7f7full;
    byte best = 0, most = 0, left = octree_length;
    uint64_t all;
    memcpy(&all, values, sizeof(all));
    for (byte i = 0; i < octree_length && left > most; i++) {
        if ((skip_air && !values[i]) || (most && values[i] == best)) {
            continue;
        }
        // the bytes that are this value are 0 in differs, each a 1 in same: they add up in the highest byte
        const uint64_t differs = all ^ values[i] * ones;
        const uint64_t same = ~(((differs & low) + low) | differs | low) >> 7;
        const byte count = same * ones >> 56;
        if (count > most) {
            most = count;
            best = values[i];
            left = octree_length - count;
        }
    }
    return best;
}

// an open one's is a coarse lod's, kept beside its children. Eight voxels have no room for theirs: their commonest, air last
static inline byte octree_value(octree_node node) {
    switch (octree_kind(node)) {
        case octree_kind_leaf: return node.bits >> 8;
        case octree_kind_open: return ((const octree_nodes*) octree_address(node))->value;
        case octree_kind_voxels: return ((const octree_voxels*) octree_address(node))->value;
        default: return octree_commonest(octree_address(node), 1);
    }
}

static inline byte octree_eight_is_alike(const byte* eight) {
    uint64_t all;
    memcpy(&all, eight, sizeof(all));
    return all == eight[0] * 0x0101010101010101ull;
}

// one of an open node's 8, in octree_positions' order
static inline octree_node octree_child(octree_node node, byte index) {
    const void* address = octree_address(node);
    if (octree_kind(node) == octree_kind_open) {
        return ((const octree_nodes*) address)->nodes[index];
    }
    if (octree_kind(node) == octree_kind_eight) {
        return octree_leaf(((const byte*) address)[index]);
    }
    const byte* eight = ((const octree_voxels*) address)->voxels[index];
    return octree_eight_is_alike(eight) ? octree_leaf(eight[0]) : octree_pointing(eight, octree_kind_eight);
}

// one of any node's 8 parts: a closed one is the same all through
static inline octree_node octree_part(octree_node node, byte index) {
    return octree_is_open(node) ? octree_child(node, index) : node;
}

// for fun/ alone: whether its children are nodes, and one of them to write to
static inline byte octree_has_nodes(octree_node node) {
    return octree_kind(node) == octree_kind_open;
}

static inline octree_node* octree_child_at(octree_node* node, byte index) {
    return &((octree_nodes*) octree_address(*node))->nodes[index];
}

// for fun/ alone: its 64 voxels to write to
static inline byte octree_has_voxels(octree_node node) {
    return octree_kind(node) == octree_kind_voxels;
}

static inline octree_voxels* octree_voxels_at(octree_node node) {
    return (octree_voxels*) octree_address(node);
}

// an open one's own, its children stay
static inline void octree_set_value(octree_node* node, byte value) {
    if (octree_has_nodes(*node)) {
        ((octree_nodes*) octree_address(*node))->value = value;
    } else if (octree_has_voxels(*node)) {
        octree_voxels_at(*node)->value = value;
    } else {
        *node = octree_leaf(value);
    }
}

// a child's position one depth down: its parent's doubled, plus its octree_positions offset
static inline byte3 octree_child_position(byte3 parent, byte index) {
    const byte3 o = octree_positions[index];
    return (byte3) { parent.x * 2 + o.x, parent.y * 2 + o.y, parent.z * 2 + o.z };
}

static inline int3 octree_child_position_int3(int3 parent, byte index) {
    const byte3 o = octree_positions[index];
    return (int3) { parent.x * 2 + o.x, parent.y * 2 + o.y, parent.z * 2 + o.z };
}

// frees all below a node, it keeps its value
static inline void octree_collapse(octree_node* node) {
    if (!node || !octree_is_open(*node)) {
        return;
    }
    const byte value = octree_value(*node);
    for (byte i = 0; octree_has_nodes(*node) && i < octree_length; i++) {
        octree_collapse(octree_child_at(node, i));
    }
    zox_free(octree_address(*node));
    *node = octree_leaf(value);
}

// closed, or 8 closed ones: what fits in an eight of an octree_voxels
static inline byte octree_fits_eight(octree_node node) {
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        if (!octree_has_nodes(node) || octree_is_open(octree_child(node, i))) {
            return 0;
        }
    }
    return 1;
}

// 8 nodes of two levels at most as 64 voxels, the nodes freed. A leaf, and nothing done, if one is deeper
static inline octree_node octree_join_voxels(octree_node kids[octree_length], byte value) {
    for (byte i = 0; i < octree_length; i++) {
        if (!octree_fits_eight(kids[i])) {
            return octree_leaf(value);
        }
    }
    octree_voxels* all = zox_malloc(sizeof(octree_voxels));
    if (!all) {
        return octree_leaf(value);
    }
    all->value = value;
    for (byte i = 0; i < octree_length; i++) {
        for (byte j = 0; j < octree_length; j++) {
            all->voxels[i][j] = octree_value(octree_part(kids[i], j));
        }
        octree_collapse(&kids[i]);
    }
    return octree_pointing(all, octree_kind_voxels);
}

// an open node of 8 that are its own from then on, value a coarse lod's: how a tree is built from below
//  - its last two levels go together, 64 voxels, once there are two
static inline octree_node octree_join(octree_node kids[octree_length], byte value) {
    byte levels = 0;
    for (byte i = 0; i < octree_length; i++) {
        levels |= octree_is_open(kids[i]);
    }
    if (levels) {
        const octree_node voxels = octree_join_voxels(kids, value);
        if (octree_is_open(voxels)) {
            return voxels;
        }
    }
    octree_nodes* all = zox_malloc(sizeof(octree_nodes));
    if (all) {
        memcpy(all->nodes, kids, sizeof(all->nodes));
        all->value = value;
        return octree_pointing(all, octree_kind_open);
    }
    for (byte i = 0; i < octree_length; i++) {
        octree_collapse(&kids[i]);
    }
    return octree_leaf(value);
}

// 8 nodes of one value below it, its own kept. A closed node, or one of 64 voxels, whose eights become nodes: for writing deeper
static inline byte octree_open(octree_node* node, byte value) {
    octree_nodes* all = zox_malloc(sizeof(octree_nodes));
    if (!all) {
        return 0;
    }
    all->value = octree_value(*node);
    for (byte i = 0; i < octree_length; i++) {
        all->nodes[i] = octree_leaf(value);
        if (octree_has_voxels(*node)) {
            octree_node leaves[octree_length];
            const octree_node eight = octree_child(*node, i);
            for (byte j = 0; j < octree_length; j++) {
                leaves[j] = octree_part(eight, j);
            }
            all->nodes[i] = octree_is_open(eight) ? octree_join(leaves, octree_value(eight)) : eight;
        }
    }
    octree_collapse(node);
    *node = octree_pointing(all, octree_kind_open);
    return 1;
}

// makes a node its last two levels, 64 voxels: a closed one's all value, its own kept. 0 if it goes deeper
static inline byte octree_open_voxels(octree_node* node, byte value) {
    if (octree_has_voxels(*node)) {
        return 1;
    }
    if (octree_has_nodes(*node)) {
        octree_nodes* all = octree_address(*node);
        const octree_node voxels = octree_join_voxels(all->nodes, all->value);
        if (!octree_is_open(voxels)) {
            return 0;
        }
        zox_free(all);
        *node = voxels;
        return 1;
    }
    octree_voxels* all = zox_malloc(sizeof(octree_voxels));
    if (!all) {
        return 0;
    }
    memset(all->voxels, value, sizeof(all->voxels));
    all->value = octree_value(*node);
    *node = octree_pointing(all, octree_kind_voxels);
    return 1;
}

// a deep copy
static inline octree_node octree_clone(octree_node node) {
    if (!octree_is_open(node)) {
        return node;
    }
    if (octree_has_voxels(node)) {
        octree_voxels* all = zox_malloc(sizeof(octree_voxels));
        if (!all) {
            return octree_leaf(octree_value(node));
        }
        *all = *octree_voxels_at(node);
        return octree_pointing(all, octree_kind_voxels);
    }
    octree_node kids[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        kids[i] = octree_clone(octree_child(node, i));
    }
    return octree_join(kids, octree_value(node));
}

// a tree of one value, open all the way down to depth
static inline octree_node octree_filled(byte value, byte depth) {
    if (!depth) {
        return octree_leaf(value);
    }
    octree_node kids[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        kids[i] = octree_filled(value, depth - 1);
    }
    return octree_join(kids, value);
}

static inline byte is_on_edge_octree(byte depth, int3 position, byte direction) {
    if (depth >= 8) {
        return 0;
    }
    short length = octree_size(depth);
    position = move_position(position, direction);
    return !(position.x >= 0 && position.x < length && position.y >= 0 && position.y < length &&  position.z >= 0 && position.z < length);
}
