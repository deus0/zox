#include "octree.c"
#include "perf.c"

void zox_tsts_navi() {
    zox_tst_add("navi_octree", zox_tst_navi_octree_ready, zox_tst_navi_octree_check, 10);
    zox_tst_set_setup("navi_octree", NULL, 1);
    zox_tst_set_manual("navi_octree");
    zox_tst_add("perf_navi_octree", zox_tst_perf_navi_ready, zox_tst_perf_navi_check, 20);
    zox_tst_set_setup("perf_navi_octree", NULL, 1);
    zox_tst_set_perf("perf_navi_octree");
}
