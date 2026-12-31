// A chunk's voxel links (VoxelLinks): the entity a voxel holds (a block vox, a block's health), a hash table by its place
//  - made with a chunk's first link, so one without any has a pointer only; its pairs gone, it stays till the chunk's vodes
//    are let go (vodes3 despawn) or the chunk is
//  - under the lock its tree has (VoxelNodeLock): these take it, those who hold it already use the table's own functions
//  - a link lasts through edits, reduced trees and coarser lods, till it's let go: whoever deletes its entity does that
//  - its table looks through 1024 pairs a bucket at the most (max_safety_checks_hashmap), about 16 thousand links a chunk:
//    4 times the voxels of one 16 a side (tst voxel_links fills one), but only half those of one 32 a side
#define voxel_links_buckets 16

// the entity linked at a voxel (the chunk's NodeDepth), 0 if none
entity chunk_voxel_link(ecs* world, entity chunk, byte3 position) {
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelLinks)) {
        return 0;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_read_begin(lock);
    const entity e = byte3_hashmap_get(zox_getv(chunk, VoxelLinks), position);
    zox_octree_read_end(lock);
    return e;
}

// links an entity to a voxel, over the one it had
void chunk_voxel_set_link(ecs* world, entity chunk, byte3 position, entity e) {
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    VoxelLinks* links = zox_getm(chunk, VoxelLinks);
    if (!links->value) {
        links->value = create_byte3_hashmap(voxel_links_buckets);
    }
    byte3_hashmap_add(links->value, position, e);
    zox_octree_lock_end(lock);
}

// lets a voxel's entity go, it stays alive
void chunk_voxel_unlink(ecs* world, entity chunk, byte3 position) {
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    byte3_hashmap_remove(zox_getm(chunk, VoxelLinks)->value, position);
    zox_octree_lock_end(lock);
}
