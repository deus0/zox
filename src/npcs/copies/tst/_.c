#include "made.c"
#include "walk.c"
#ifndef zox_disable_net
    #include "lan.c"
    #include "door.c"
    #include "host.c"
#endif

void zox_tsts_npccopies(ecs* world) {
    (void) world;
    zox_tst_add("npc_copies", zox_tst_npc_copies_ready, zox_tst_npc_copies_check, 30);
    zox_tst_set_manual("npc_copies");
    zox_tst_set_setup("npc_copies", NULL, 1);
    zox_tst_add("npc_copies_walk", zox_tst_npc_copies_walk_ready, NULL, 10);
    zox_tst_set_manual("npc_copies_walk");
    zox_tst_set_setup("npc_copies_walk", NULL, 1);
#ifndef zox_disable_net
    zox_tst_add_machines("network_lan_npcs", zox_tst_network_lan_npcs_ready, zox_tst_network_lan_npcs_check, 40);
    zox_tst_add_machines("network_lan_door", zox_tst_network_lan_door_ready, zox_tst_network_lan_door_check, 40);
    zox_tst_add_machines("network_lan_host_npcs", zox_tst_network_lan_host_npcs_ready, zox_tst_network_lan_host_npcs_check, 60);
#endif
}
