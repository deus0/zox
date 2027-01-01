// =======================================
// print_octree_recursive.h
// Generic octree printer for ptr-first structs
// =======================================

static void print_octree_recursive(octree_node node, byte depth, byte target_depth, byte3 pos, const char* prefix) {

    // At target depth, print value
    if (depth == target_depth) {
        const ushort value = octree_value(node);
        zox_log("%s[%u,%u,%u] = %u", prefix, pos.x, pos.y, pos.z, value);
        return;
    }

    if (!octree_is_open(node)) return; // stop if children missing

    // Recurse into 8 children
    for (byte i = 0; i < 8; i++) {
        byte3 child_pos = { pos.x*2 + (i&1), pos.y*2 + ((i>>1)&1), pos.z*2 + ((i>>2)&1) };
        print_octree_recursive(octree_child(node, i), depth+1, target_depth, child_pos, prefix);
    }
}

// Macro wrapper to keep old interface
#define print_octree_layer(root, target_depth, TypeName) \
do { \
    byte3 pos = {0,0,0}; \
    print_octree_recursive(*(root), 0, (target_depth), pos, #TypeName); \
} while(0)
