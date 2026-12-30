#include "land.c"
#include "share.c"

void define_systems_controllersnet(ecs* world) {
    zox_system(
        net_peer_land_system,
        zoxp_update,
        [in] networking.NetTick,
        [in] transforms3.Position3D,
        [none] networking.NetPeer
    );
    zox_system(
        net_share_open_system,
        zoxp_update,
        [none] networking.NetJournal
    );
    zox_system(
        net_realm_elsewhere_system,
        zoxp_update,
        [none] networking.NetPlayer,
        [none] networking.NetJoined
    );
    zox_system(
        net_on_ground_system,
        zoxp_update,
        [in] physics.Grounded,
        [out] networking.NetOnGround
    );
}
