#include "edits.c"
#include "saved.c"
#include "host.c"
#include "kept.c"
#include "long.c"

void zox_tsts_chunks3net() {
    zox_tst_add("network_edits", zox_tst_network_edits_ready, zox_tst_network_edits_check, 20);
    zox_tst_set_setup("network_edits", NULL, 1);
    zox_tst_set_manual("network_edits");
    zox_tst_add("network_edits_saved", zox_tst_network_edits_saved_ready, zox_tst_network_edits_saved_check, 20);
    zox_tst_set_setup("network_edits_saved", NULL, 1);
    zox_tst_set_manual("network_edits_saved");
    zox_tst_add("network_edits_host", zox_tst_network_edits_host_ready, NULL, 20);
    zox_tst_set_setup("network_edits_host", NULL, 1);
    zox_tst_set_manual("network_edits_host");
    zox_tst_add("network_edits_kept", zox_tst_network_edits_kept_ready, zox_tst_network_edits_kept_check, 20);
    zox_tst_set_setup("network_edits_kept", NULL, 1);
    zox_tst_set_manual("network_edits_kept");
    zox_tst_add("network_edits_long", zox_tst_network_edits_long_ready, NULL, 20);
    zox_tst_set_setup("network_edits_long", NULL, 1);
    zox_tst_set_manual("network_edits_long");
}
