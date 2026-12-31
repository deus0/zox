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
        octree_raise_to_max(lights, 1);
        octree_raise_to_max(block_lights, 1);
        if (locks_enabled) {
            spin_unlock(&lightlock->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(light_node_reduce_system);
