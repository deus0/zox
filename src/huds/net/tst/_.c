#include "helpers.c"
#include "menu_rooms.c"
#include "lan_players.c"
#include "news.c"

void zox_tsts_huds_net() {
    zox_tst_add("network_menu_rooms", zox_tst_network_menu_rooms_ready, zox_tst_network_menu_rooms_check, 15);
    zox_tst_huds_set_app("network_menu_rooms");
    zox_tst_add_machines("network_lan_players", zox_tst_network_lan_players_ready, zox_tst_network_lan_players_check, 20);
    zox_tst_set_manual("network_lan_players");
    zox_tst_add("network_news", zox_tst_maths_ready, zox_tst_network_news_check, 15);
    zox_tst_set_setup("network_news", NULL, 1);
    zox_tst_set_manual("network_news");
}
