void zox_systems_games_net(ecs* world) {
    zox_system(
        net_realm_send_system,
        zoxp_update,
        [in] networking.SocketLink,
        [out] networking.ReliableQueue,
        [out] networking.NetSequence,
        [none] networking.NetRoom
    );
    zox_system_1(
        net_realm_receive_system,
        zoxp_spawn,
        [in] networking.PacketQueue,
        [none] networking.NetPlayer
    );
}