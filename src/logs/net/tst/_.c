#include "lan.c"
#include "line.c"

void zox_tsts_chat() {
    zox_tst_add_machines("network_lan_chat", zox_tst_network_lan_chat_ready, zox_tst_network_lan_chat_check, 20);
    zox_tst_add("chat_line", zox_tst_chat_line_ready, zox_tst_chat_line_check, 20);
    zox_tst_huds_set_app("chat_line");
    zox_tst_set_args("chat_line", "--window 320x240");
    zox_tst_set_manual("chat_line");
}
