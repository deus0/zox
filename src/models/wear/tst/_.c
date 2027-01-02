#include "wear_hang.c"
#include "wear_fit.c"
#include "cloth_drape.c"
#include "cloth_shell.c"

static void zox_tsts_wear(void) {
    zox_tst_add("wear_fit", zox_tst_wear_fit_ready, zox_tst_wear_fit_check, 20);
    zox_tst_set_setup("wear_fit", NULL, 1);
    zox_tst_set_manual("wear_fit");
    zox_tst_add("wear_hang", zox_tst_wear_hang_ready, zox_tst_wear_hang_check, 10);
    zox_tst_set_setup("wear_hang", NULL, 1);
    zox_tst_set_manual("wear_hang");
    zox_tst_add("cloth_drape", zox_tst_cloth_drape_ready, zox_tst_cloth_drape_check, 5);
    zox_tst_set_setup("cloth_drape", NULL, 1);
    zox_tst_set_manual("cloth_drape");
    zox_tst_add("cloth_shell", zox_tst_cloth_drape_ready, zox_tst_cloth_shell_check, 5);
    zox_tst_set_setup("cloth_shell", NULL, 1);
    zox_tst_set_manual("cloth_shell");
}
