#include "fixture.c"
#include "copies.c"
#include "near.c"
#include "moves.c"
#include "taken.c"
#ifndef zox_disable_net
    #include "lan.c"
    #include "lan_near.c"
    #include "lan_moves.c"
    #include "keep_time.c"
#endif

void zox_tsts_sharing(ecs* world) {
    zox_tst_sharing_components(world);
    zox_tst_add("sharing_copies", zox_tst_sharing_ready, zox_tst_sharing_copies_check, 30);
    zox_tst_set_manual("sharing_copies");
    zox_tst_add("sharing_behind", zox_tst_sharing_ready, zox_tst_sharing_behind_check, 30);
    zox_tst_set_manual("sharing_behind");
    zox_tst_add("sharing_between", zox_tst_sharing_ready, zox_tst_sharing_between_check, 30);
    zox_tst_set_manual("sharing_between");
    zox_tst_add("sharing_broken", zox_tst_sharing_ready, zox_tst_sharing_broken_check, 60);
    zox_tst_set_manual("sharing_broken");
    zox_tst_add("sharing_near", zox_tst_sharing_ready, zox_tst_sharing_near_check, 30);
    zox_tst_set_manual("sharing_near");
    zox_tst_add("sharing_near_first", zox_tst_sharing_ready, zox_tst_sharing_near_first_check, 30);
    zox_tst_set_manual("sharing_near_first");
    zox_tst_add("sharing_moves", zox_tst_sharing_ready, zox_tst_sharing_moves_check, 30);
    zox_tst_set_manual("sharing_moves");
    zox_tst_add("sharing_moves_lost", zox_tst_sharing_ready, zox_tst_sharing_moves_lost_check, 30);
    zox_tst_set_manual("sharing_moves_lost");
    zox_tst_add("sharing_moves_bare", zox_tst_sharing_ready, zox_tst_sharing_moves_bare_check, 30);
    zox_tst_set_manual("sharing_moves_bare");
    zox_tst_add("sharing_moves_owner", zox_tst_sharing_ready, zox_tst_sharing_moves_owner_check, 30);
    zox_tst_set_manual("sharing_moves_owner");
    zox_tst_add("sharing_moves_nowhere", zox_tst_sharing_ready, zox_tst_sharing_moves_nowhere_check, 30);
    zox_tst_set_manual("sharing_moves_nowhere");
    zox_tst_add("sharing_taken", zox_tst_sharing_ready, zox_tst_sharing_taken_check, 30);
    zox_tst_set_manual("sharing_taken");
#ifndef zox_disable_net
    zox_tst_add("network_keeps_time", zox_tst_network_keeps_time_ready, zox_tst_network_keeps_time_check, 30);
    zox_tst_set_setup("network_keeps_time", NULL, 1);
    zox_tst_set_manual("network_keeps_time");
    zox_tst_add_machines("network_lan_sharing", zox_tst_network_lan_sharing_ready, zox_tst_network_lan_sharing_check, 30);
    zox_tst_add_machines("network_lan_near", zox_tst_network_lan_near_ready, zox_tst_network_lan_near_check, 30);
    zox_tst_add_machines("network_lan_moves", zox_tst_network_lan_moves_ready, zox_tst_network_lan_moves_check, 30);
#endif
}
