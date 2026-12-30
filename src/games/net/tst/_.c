#include "not_ready.c"

static void zox_tsts_gamesnet() {
    zox_tst_add("network_not_ready", zox_tst_network_not_ready_ready, NULL, 20);
    zox_tst_set_setup("network_not_ready", NULL, 1);
    zox_tst_set_manual("network_not_ready");
}
