#include "share.c"

void zox_systems_chunks3net(ecs* world) {
    // main thread, in zoxp_spawn with those it's between (chunks3/edits/sys): it writes its realm's terrain's and its peers' journals
    zox_system_1(
        edits_share_system,
        zoxp_spawn,
        [in] networking.SocketLink,
        [none] networking.PacketReciever
    );
}
