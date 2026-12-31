// Tree Traversal Functions

static inline byte octree_max_value(octree_node node) {
    byte max = octree_value(node);
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        const byte child_max = octree_max_value(octree_child(node, i));
        max = child_max > max ? child_max : max;
    }
    return max;
}

// collapses node if its 8 children are closed leaves of one value
static inline byte collapse_octree_branch(octree_node* node) {
    if (!octree_is_open(*node)) {
        return 0;
    }
    const byte first_value = octree_value(octree_child(*node, 0));
    for (byte i = 0; i < octree_length; i++) {
        const octree_node child = octree_child(*node, i);
        // NOTE: an open one blocks the collapse
        if (octree_is_open(child) || octree_value(child) != first_value) {
            return 0;
        }
    }
    octree_collapse(node);
    octree_set_value(node, first_value);
    return 1;
}

// bottom up collapse of uniform branches, returns 1 if node itself collapsed
static inline byte reduce_octree_node(octree_node* node) {
    if (!octree_is_open(*node)) {
        return 0;
    }
    for (byte i = 0; octree_has_nodes(*node) && i < octree_length; i++) {
        reduce_octree_node(octree_child_at(node, i));
    }
    return collapse_octree_branch(node);
}

// every value in a tree (each node's, open ones' too, as is_in_octree and octree_max_value read them) marked in
//  in[256], one walk: a palette's colours checked without a walk each
static inline void octree_values_in(octree_node node, byte* in) {
    in[octree_value(node)] = 1;
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        octree_values_in(octree_child(node, i), in);
    }
}

// each node's value, open ones' too, to what it stands for now (to[256]): a chunk's places moved, a file's blocks renumbered
static inline void octree_map_values(octree_node* node, const byte* to) {
    octree_set_value(node, to[octree_value(*node)]);
    for (byte i = 0; octree_has_nodes(*node) && i < octree_length; i++) {
        octree_map_values(octree_child_at(node, i), to);
    }
    for (byte i = 0; octree_has_voxels(*node) && i < octree_length * octree_length; i++) {
        byte* voxel = &octree_voxels_at(*node)->voxels[i / octree_length][i % octree_length];
        *voxel = to[*voxel];
    }
}

static inline byte is_in_octree(octree_node node, byte check) {
    if (octree_value(node) == check) {
        return 1;
    }
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        if (is_in_octree(octree_child(node, i), check)) {
            return 1;
        }
    }
    return 0;
}

// most popular value of an open node's 8 children, first found wins ties
//  - skip_air: air never wins (VoxelNode), so lods of thin solids stay visible
static inline byte octree_children_mode(octree_node node, byte skip_air) {
    byte values[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        values[i] = octree_value(octree_child(node, i));
    }
    return octree_commonest(values, skip_air);
}

// NOTE: Optimizes octree by picking most popular value, parents become lod values
static inline void optimize_octree_node(octree_node* node, byte skip_air) {
    if (!octree_is_open(*node)) {
        return;
    }
    for (byte i = 0; octree_has_nodes(*node) && i < octree_length; i++) {
        optimize_octree_node(octree_child_at(node, i), skip_air);
    }
    octree_set_value(node, octree_children_mode(*node, skip_air));
}

// optimize + reduce in one bottom up pass, returns 1 if node itself collapsed
static inline byte optimize_reduce_octree_node(octree_node* node, byte skip_air) {
    if (!octree_is_open(*node)) {
        return 0;
    }
    for (byte i = 0; octree_has_nodes(*node) && i < octree_length; i++) {
        optimize_reduce_octree_node(octree_child_at(node, i), skip_air);
    }
    octree_set_value(node, octree_children_mode(*node, skip_air));
    return collapse_octree_branch(node);
}

// NOTE: Optimizes octree by picking highest value, returns it
//  - reduce: those whose children are closed and all of that one collapse
static inline byte octree_raise_to_max(octree_node* node, byte reduce) {
    if (!octree_is_open(*node)) {
        return octree_value(*node);
    }
    byte max = 0;
    for (byte i = 0; i < octree_length; i++) {
        const byte value = octree_has_nodes(*node) ? octree_raise_to_max(octree_child_at(node, i), reduce) :
            octree_max_value(octree_child(*node, i));
        max = value > max ? value : max;
    }
    octree_set_value(node, max);
    if (reduce) {
        collapse_octree_branch(node);
    }
    return max;
}

static inline void get_octree_bounds_node(octree_node node, byte3 position, byte size, byte3* bounds) {
    // Solid leaf fills entire region
    if (!octree_is_open(node)) {
        if (!octree_value(node)) {
            return;
        }
        byte3 end = byte3_add(position, byte3_single(size));
        if (end.x > bounds->x) bounds->x = end.x;
        if (end.y > bounds->y) bounds->y = end.y;
        if (end.z > bounds->z) bounds->z = end.z;
        return;
    }
    byte half = size >> 1;
    for (byte i = 0; i < octree_length; i++) {
        byte3 child_position = position;
        if (i & 1) child_position.x += half;
        if (i & 2) child_position.y += half;
        if (i & 4) child_position.z += half;
        get_octree_bounds_node(octree_child(node, i), child_position, half, bounds);
    }
}

static inline byte3 get_octree_bounds(octree_node node, byte depth) {
    byte3 bounds = byte3_zero;
    get_octree_bounds_node(node, byte3_zero, (byte) (1 << depth), &bounds);
    return bounds;
}

// a face of the tree (axis 0 x, 1 y, 2 z; positive: its far side) reads the same at depth fine as at depth coarse
//  (coarse < fine, a lod change seen from that side): a closed node is one value through its cube, so only what's open
//  below coarse is walked, the face's half of its children (a lookup from the root for every fine cell was ~10us a
//  chunk face). level 0 and want 0 from the root
static inline byte octree_face_same_at_depths(octree_node node, byte level, byte coarse, byte fine, byte axis,
    byte positive, byte want)
{
    if (level == coarse) {
        want = octree_value(node);
    }
    if (!octree_is_open(node) || level == fine) {
        return level <= coarse || octree_value(node) == want;
    }
    for (byte i = 0; i < octree_length; i++) {
        if (((i >> axis) & 1) == positive &&
            !octree_face_same_at_depths(octree_child(node, i), level + 1, coarse, fine, axis, positive, want))
        {
            return 0;
        }
    }
    return 1;
}
