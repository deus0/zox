#include "body_follow.c"
#include "join_game.c"
#include "host_game.c"
#include "pair.c"
#include "voxels.c"
#include "lan_voxels.c"
#include "land.c"

void zox_tsts_controllers_net() {
    zox_tst_add("network_body_follow", zox_tst_network_body_follow_ready, zox_tst_network_body_follow_check, 10);
    zox_tst_set_setup("network_body_follow", NULL, 1);
#ifndef zox_module_universe
    zox_tst_add("network_join_game", zox_tst_network_join_game_ready, zox_tst_network_join_game_check, 90);
    zox_tst_set_args("network_join_game", "--window 128x128");
    zox_tst_set_setup("network_join_game", NULL, 1);
    zox_tst_set_manual("network_join_game");    // till it's remade, doc/todo/engine_tests.md
    zox_tst_add("network_host_game", zox_tst_network_host_game_ready, zox_tst_network_host_game_check, 60);
    zox_tst_set_args("network_host_game", "--window 128x128");
    zox_tst_set_setup("network_host_game", NULL, 1);
    zox_tst_add("network_voxels", zox_tst_network_voxels_ready, zox_tst_network_voxels_check, 60);
    zox_tst_set_args("network_voxels", "--window 128x128");
    zox_tst_set_app("network_host_game");
    zox_tst_set_app("network_join_game");
    zox_tst_set_app("network_voxels");
#endif
    zox_tst_add_machines("network_lan_voxels", zox_tst_network_lan_voxels_ready, zox_tst_network_lan_voxels_check, 20);
    zox_tst_add("network_peer_land", zox_tst_network_peer_land_ready, zox_tst_network_peer_land_check, 60);
    zox_tst_set_manual("network_peer_land");
    // two processes (bsh/tests/machines.sh): the host in a game, its client from the menus. By hand, they draw
    zox_tst_add("network_pair", zox_tst_network_pair_ready, zox_tst_network_pair_check, 120);
    zox_tst_set_game("network_pair");
    zox_tst_set_manual("network_pair");
    zox_tst_add("network_pair_client", zox_tst_network_pair_client_ready, zox_tst_network_pair_client_check, 120);
    zox_tst_set_setup("network_pair_client", NULL, 1);
    zox_tst_set_game("network_pair_client");
    zox_tst_set_manual("network_pair_client");
}
