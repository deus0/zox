// a block was switched here, by whoever: an edit, its terrain collects it (sys/collect.c). From a worker too: under its chunk's lock
void chunk_block_switched(ecs* world, entity chunk, byte3 position) {
    if (zox_valid(chunk) && zox_has(chunk, BlockSwitches)) {
        spinlock* lock = zox_octree_lock(world, chunk);
        zox_octree_lock_begin(lock);
        add_to_BlockSwitches(zox_getm(chunk, BlockSwitches), position);
        zox_octree_lock_end(lock);
    }
}
