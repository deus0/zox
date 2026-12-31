/*
 * +--------------------------------------------------------------+
 * | Zox Module: Gravities                                        |
 * |                                                              |
 * |  Gravity Fields - Gravity Cubes - Bodies Pulled By Them      |
 * |                                                              |
 * |  Uses: Chunks - Block Datas - Octrees - Physics3             |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a terrain chunk's GravityOctree: where gravity pulls, a byte a voxel (0 the realm's own, down; else a
 *    direction, fun.c), beside its voxels as its LightOctree is
 *  - a gravity cube (BlockGravity) switched on (its chunk's ActiveOctree, as an open door: a right click, block_toggle)
 *    pulls a sphere round it, gravity_radius blocks, its way (any of 6, the way its placer looked: its block data,
 *    BlockPointed); where spheres overlap the nearest cube's way
 *  - the field is worked out from the cubes switched on near a chunk (gravity_rebuild): when a chunk's voxels change
 *    (VoxelNodeDirty: generated, loaded, edited) and when a cube is toggled (gravity_dirty_around), by an observer
 *    (GravityDirty), on the main thread
 *  - a body with TerrainGravity (characters) takes its Gravity3D from the field where it is, every frame
 *    (terrain_gravity_system), and stands on it: its up turned to its gravity's (gravity_upright_system), a Balanced one by its own torque (balance3_system)
 *  - debug: the gizmos' Gravity button draws the fields round the camera (dbg.c)
 */
#include "com/_.c"
#include "fun.c"
#include "sys.c"
#include "sys/_.c"
#include "eve/_.c"
#include "dbg.c"

void prefab_add_gravity(ecs* world) {
    zox_set(prefab_chunk_terrain, GravityOctree, octree_leaf_init(gravity_default));
}

void import_gravities(ecs* world) {
    zox_module(gravities);
    zox_components_gravities(world);
    zox_systems_gravity(world);
    zox_events_gravity(world);
    zoxd_systems_gravity_debug(world);
    prefab_add_gravity(world);
}
