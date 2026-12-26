#include "limbs.c"

static void zox_tsts_limbs(void) {
    zox_tst_add("model_limbs", zox_tst_model_limbs_ready, zox_tst_model_limbs_check, 30);
    zox_tst_set_setup("model_limbs", NULL, 1);
}
