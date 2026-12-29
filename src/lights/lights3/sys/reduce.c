// a node's value the most of its children's, collapsed when they're closed and all of that one; returns it
static inline ushort reduce_max_octree_node(void* node, size_t stride) {
    void* kids = octree_children(node, 0);
    if (!kids) {
        return octree_value(node);
    }
    ushort max = 0;
    for (byte i = 0; i < octree_length; i++) {
        const ushort value = reduce_max_octree_node(octree_child(kids, i, stride), stride);
        max = value > max ? value : max;
    }
    octree_set_value(node, max);
    collapse_octree_branch(node, stride, 0);
    return max;
}

// Groups same nodes when dirty
void light_node_reduce_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(LightLock);
    zox_sys_out(LightOctree);
    zox_sys_out(BlockLightOctree);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(LightLock, lightlock);
        zox_sys_o(LightOctree, lights);
        zox_sys_o(BlockLightOctree, block_lights);
        if (locks_enabled) {
            spin_lock(&lightlock->value);
        }
        reduce_max_octree_node(lights, sizeof(LightOctree));
        reduce_max_octree_node(block_lights, sizeof(BlockLightOctree));
        if (locks_enabled) {
            spin_unlock(&lightlock->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(light_node_reduce_system);
