#include "node.c"
#include "safety.c"
#include "positions.c"
#include "vox_bounds.c"
#include "io.c"
#include "block_shifts.c"
#include "block_data.c"
#include "block_joins.c"
#include "debug_octree.c"
#include "combine_colors.c"
#include "combine_many_parts.c"
#include "combine_far.c"
#include "combine_skirt.c"
#include "combine_beside.c"
#include "combine_tuck.c"
#include "combine_hang.c"
#include "combine_locks.c"
#include "chunk_places.c"
#include "edits_in_a_row.c"
#include "edit_wide_values.c"
#include "chunk_blocks.c"
#include "voxel_links.c"
#include "perf_nodes.c"
#include "chunk_distances.c"
#include "active_octree_file.c"

void zox_tests_chunks3(ecs* world) {
    zox_tst_add("block_data_find", zox_tst_block_data_find_ready, zox_tst_block_data_find_check, 10);
    zox_tst_set_setup("block_data_find", NULL, 1);
    zox_tst_add("block_joins", zox_tst_maths_ready, zox_tst_block_joins_check, 10);
    zox_tst_add("chunk_places", zox_tst_chunk_places_ready, zox_tst_chunk_places_check, 10);
    zox_tst_set_setup("chunk_places", NULL, 1);
    zox_tsts_edits_in_a_row(world);
    zox_tst_set_setup("edits_in_a_row", NULL, 1);
    zox_tsts_edit_wide_values(world);
    zox_tsts_chunk_blocks(world);
    zox_tsts_voxel_links(world);
    zox_tst_add("vox_bounds", tst_vox_bounds_ready, tst_vox_bounds_check, 10);
    zox_tst_set_setup("vox_bounds", NULL, 1);
    zox_tsts_perf_nodes();
    zox_tst_add("chunk_distances", zox_tst_chunk_distances_ready, zox_tst_chunk_distances_check, 10);
    zox_tst_set_setup("chunk_distances", NULL, 1);
    zox_tst_add("active_octree_file", zox_tst_active_octree_file_ready, zox_tst_active_octree_file_check, 10);
    zox_tst_set_setup("active_octree_file", NULL, 1);
    // test_nodes(world, 1000, 5);
    // TODO: Make test crash it without safety locks
    // TODO: Detect corruption properly
    // A/B Testing for VoxelNodeLocks
#ifdef zox_tests_chunks3_safety  // a stress test, off (zox_tests is every test build)
    zox_tst_chunks3_safety(world);
#endif
}
