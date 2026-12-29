// tst: network_lan, a host and two clients on machines of their own find each other and see each other move
//  - the host opens a room, each client finds it by asking the lan, at an address that isn't its own, and joins it
//  - each has a peer for every other. Everyone moves to a place of its own, and is seen there by all the others
//  - network_lan_vpn is the same where a vpn has the way out, which takes 255.255.255.255
//  - run: bash bsh/tst.sh network_lan
static entity zox_tst_lan_player = 0;       // whose room or net player it is, a bare entity
static entity zox_tst_lan_character = 0;    // what it streams, one too
static entity zox_tst_lan_link = 0;         // its room or net player

// where a peer of an id goes
static float3 zox_tst_lan_place(byte id) {
    return (float3) { 3 + id * 2, id, -5 };
}

// in the room with the rest, 0 till everyone is
static byte zox_tst_lan_joined(ecs* world) {
    if (zox_tst_lan_link) {
        return 1;
    }
    if (!zox_tst_lan_player) {
        zox_tst_lan_player = zox_new();
        zox_tst_lan_character = zox_new();
        zox_setv(zox_tst_lan_character, Position3D, float3_zero);
        zox_setv(zox_tst_lan_character, Rotation3D, float4_identity);
        return 0;
    }
    zox_tst_lan_link = zox_tst_room_ready(world, zox_tst_lan_player, zox_tst_lan_character);
    return zox_tst_lan_link != 0;
}

static byte zox_tst_lan_id(ecs* world) {
    return zox_has(zox_tst_lan_link, NetRoom) ? zox_net_host_peer : zox_getv(zox_tst_lan_link, NetPeerId);
}

byte zox_tst_network_lan_ready(ecs* world) {
    if (!zox_tst_lan_joined(world)) {
        return 0;
    }
    zox_setv(zox_tst_lan_character, Position3D, zox_tst_lan_place(zox_tst_lan_id(world)));
    zox_tst_waiting = "every other one where it went";
    entity peers[zox_net_peers_max];
    const uint count = net_peers(world, zox_tst_lan_link, peers, zox_net_peers_max);
    for (uint i = 0; i < count; i++) {
        if (float3_distance(zox_getv(peers[i], NetPosition), zox_tst_lan_place(zox_getv(peers[i], NetPeerId))) > 0.01f) {
            return 0;
        }
    }
    zox_tst_waiting = "the others to have seen everyone";
    return zox_tst_meet("seen");
}

void zox_tst_network_lan_check(ecs* world) {
    zox_tst_check(zox_tst_lan_link && zox_tst_netpeers_count(world, zox_tst_lan_link) == zox_tst_clients(),
        "it knows [%u] others, expected [%u]", zox_tst_lan_link ? zox_tst_netpeers_count(world, zox_tst_lan_link) : 0,
        zox_tst_clients());
    if (zox_tst_lan_link && zox_tst_machine()) {
        const entity host = net_host_connection(world, zox_tst_lan_link);
        zox_tst_check(!byte4_equals(zox_getv(host, TargetNetAddress), zox_tst_network_loopback),
            "the host was found on loopback, they are on one machine");
    }
}

// tst: network_lan_leave, a client leaves a room of three, then the host closes it
//  - peer 1 leaves: it's gone for the host and for peer 2, who still have each other
//  - the host leaves: peer 2 hosts the room, alone
//  - run: bash bsh/tst.sh network_lan_leave
static byte zox_tst_lan_leave_stage = 0;
static byte zox_tst_lan_leave_id = 0;       // which peer this one is
static byte zox_tst_lan_leave_gone = 0;     // peer 1 went and the rest stayed

byte zox_tst_network_lan_leave_ready(ecs* world) {
    const byte leaves = zox_tst_lan_leave_id == 1;
    const byte hosts = zox_tst_lan_leave_id == zox_net_host_peer;
    if (zox_tst_lan_leave_stage == 0) {
        if (!zox_tst_lan_joined(world)) {
            return 0;
        }
        zox_tst_lan_leave_id = zox_tst_lan_id(world);
        zox_tst_lan_leave_stage = 1;
        return 0;
    }
    if (zox_tst_lan_leave_stage == 1) {
        zox_tst_waiting = "peer 1 to be gone";
        if (leaves) {
            net_leave(world, zox_tst_lan_player);
        } else if (zox_tst_netpeers_peer(world, zox_tst_lan_link, 1)) {
            return 0;
        } else {
            zox_tst_lan_leave_gone = zox_tst_netpeers_peer(world, zox_tst_lan_link, hosts ? 2 : zox_net_host_peer) != 0;
        }
        zox_tst_lan_leave_stage = 2;
    }
    if (zox_tst_lan_leave_stage == 2) {
        zox_tst_waiting = "the others to see peer 1 gone";
        if (!zox_tst_meet("left")) {
            return 0;
        }
        if (hosts) {
            net_leave(world, zox_tst_lan_player);
        }
        zox_tst_lan_leave_stage = 3;
    }
    zox_tst_waiting = "the last one to host the room";
    return (leaves || hosts || (zox_has(zox_tst_lan_link, NetRoom) && !zox_tst_netpeers_count(world, zox_tst_lan_link))) && zox_tst_meet("closed");
}

void zox_tst_network_lan_leave_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_lan_leave_stage == 3, "it got to step [%i] of 3", zox_tst_lan_leave_stage);
    zox_tst_check(zox_tst_lan_leave_id == 1 || zox_tst_lan_leave_gone, "the others went with peer 1");
}

static void zox_tsts_lan() {
    zox_tst_add_machines("network_lan", zox_tst_network_lan_ready, zox_tst_network_lan_check, 20);
    zox_tst_add_machines("network_lan_vpn", zox_tst_network_lan_ready, zox_tst_network_lan_check, 20);
    zox_tst_add_machines("network_lan_leave", zox_tst_network_lan_leave_ready, zox_tst_network_lan_leave_check, 20);
}
