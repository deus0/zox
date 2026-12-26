#include "rock.c"
#include "tree.c"

static void zox_tsts_poly_models(void) {
    zox_tst_add("rock_shape", zox_tst_rock_ready, zox_tst_rock_check, 10);
    zox_tst_set_manual("rock_shape");
    zox_tst_set_setup("rock_shape", NULL, 1);
    zox_tst_add("tree_shape", zox_tst_tree_ready, zox_tst_tree_check, 10);
    zox_tst_set_manual("tree_shape");
    zox_tst_set_setup("tree_shape", NULL, 1);
}
