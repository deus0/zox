/*
 *  Octrees
 *
 *      - sparse voxel trees: a node (octree_node, dat/nodes.c) is one value or 8 children
 *      - plain c on top of core, no systems: the voxel modules (chunks, lights, models, terrains) name their
 *        octree components with these macros (VoxelNode, LightOctree, ActiveOctree, GravityOctree..)
 *      - doc/modules/octrees.md
 *
 * */
#include "dat/nodes.c"
#include "fun/_.c"
#include "com/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_octrees(ecs* world) {
    zox_module(octrees);
#ifdef zox_tests
    zox_tsts_octrees(world);
#endif
}
