// Debug helpers: a node count, an invariant check and a dump, any octree type (tst octree_validate)

// every node in the tree, node itself included, each voxel of an open eight one
static uint octree_count_nodes(octree_node node) {
    uint count = 1;
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        count += octree_count_nodes(octree_child(node, i));
    }
    return count;
}

// a node's broken invariant, NULL if none
//  - children only above max_depth (the tree's depth), their address a multiple of 8
static inline const char* octree_node_error(octree_node node, byte depth, byte max_depth) {
    if (octree_is_open(node) && depth >= max_depth) {
        return "children below the tree's depth";
    }
    if (octree_is_open(node) && (uintptr_t) octree_address(node) & 7) {
        return "children not aligned";
    }
    return NULL;
}

// a tree's broken invariants counted (the first 8 logged), 0 for a valid one
static uint octree_validate(octree_node node, byte depth, byte max_depth, byte3 position, uint errors) {
    const char* error = octree_node_error(node, depth, max_depth);
    if (error) {
        if (errors < 8) {
            zox_loge("[octree_validate] %s: depth [%i] position [%ix%ix%i] value [%i]",
                error, depth, position.x, position.y, position.z, octree_value(node));
        }
        return errors + 1;
    }
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        errors = octree_validate(octree_child(node, i), depth + 1, max_depth, octree_child_position(position, i), errors);
    }
    return errors;
}

// logs a tree, a line a node (its depth, position, value, open), no deeper than max_depth
static void octree_dump(octree_node node, byte depth, byte max_depth, byte3 position) {
    zox_log("%*s[%i] %ix%ix%i value [%i]%s", depth * 2, "", depth, position.x, position.y, position.z,
        octree_value(node), octree_is_open(node) ? " open" : "");
    for (byte i = 0; octree_is_open(node) && depth < max_depth && i < octree_length; i++) {
        octree_dump(octree_child(node, i), depth + 1, max_depth, octree_child_position(position, i));
    }
}

// what a tree takes beside its own node, malloc's share aside
static uint octree_count_bytes(octree_node node) {
    if (octree_has_voxels(node)) {
        return sizeof(octree_voxels);
    }
    uint bytes = octree_has_nodes(node) ? sizeof(octree_nodes) : 0;
    for (byte i = 0; octree_has_nodes(node) && i < octree_length; i++) {
        bytes += octree_count_bytes(octree_child(node, i));
    }
    return bytes;
}
