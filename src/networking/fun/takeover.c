// A room whose host is gone goes on with one of its players (doc/modules/networking.md#when-the-host-drops)
//  - the one with the lowest number takes over. The next waits net_turn_wait more for its word, then does it itself
//  - one with nothing to host yet (NetNotReady) doesn't: the next does as its wait ends
//  - who took over says so once a second to those it doesn't hear: who lost their host go to it. Of two hosts the earlier goes on, so the
//    first one always does

// a host's place among a room's hosts: how many there were before it, then its number then. The first's is 0
static inline uint net_turn_next(uint turn, byte id) {
    return ((turn >> 8) + 1) << 8 | id;
}

// something its player is to be told of its room, however often it happens (huds/net)
void net_news(ecs* world, entity e, byte news) {
    const entity player = zox_get_link(world, e, NetLink);
    if (zox_valid(player)) {
        zox_setv(player, NetNews, news);
    }
}

// where a peer is, as another's told: one here on the host's own machine has no address, it's where the host is
static inline void packet_write_endpoint(PacketWriter* w, byte4 ip, int port) {
    const byte4 told = ip.x == 127 ? (byte4) { 0, 0, 0, 0 } : ip;
    packet_write_bytes(w, &told, 4);
    packet_write_ushort(w, (ushort) port);
}

static inline NetEndpoint packet_read_endpoint(PacketReader* r, byte4 from) {
    NetEndpoint at = { .ip = from };
    const byte* ip = packet_read_bytes(r, 4);
    if (ip && ip[0]) {
        at.ip = (byte4) { ip[0], ip[1], ip[2], ip[3] };
    }
    at.port = packet_read_ushort(r);
    return at;
}

// a peer joined, or is already there: its id, seed, transform and where it is
static inline PacketWriter net_peer_packet(byte id, lint seed, float3 position, float4 rotation, byte4 ip, int port) {
    PacketWriter w = packet_writer_reliable(zox_packet_peer);
    packet_write_byte(&w, id);
    packet_write_lint(&w, seed);
    packet_write_float3(&w, position);
    packet_write_float4(&w, rotation);
    packet_write_endpoint(&w, ip, port);
    return w;
}

// the same of one that's here
static inline PacketWriter net_peer_here_packet(ecs* world, entity peer) {
    return net_peer_packet(zox_getv(peer, NetPeerId), zox_getv(peer, Seed), zox_getv(peer, NetPosition), zox_getv(peer, NetRotation),
        zox_getv(peer, TargetNetAddress), zox_getv(peer, TargetNetPort));
}

// whether nothing came by a connection for so long. One without a time isn't waited for
static inline byte net_silent(ecs* world, entity connection, double seconds) {
    return zox_has(connection, NetLastSeen) && zox_net_clock() - zox_getv(connection, NetLastSeen) > seconds;
}

// whether a peer's join is another one than it came with: it left without this host knowing, and is back
static byte net_joins_again(ecs* world, entity peer, uint number) {
    const uint last = zox_getv(peer, NetJoinNumber);
    if (!last) {
        zox_setv(peer, NetJoinNumber, number);
    }
    return last && last != number;
}

// who hosts a room now: whoever says it, or with a place who's there
static inline PacketWriter net_hosted_packet(uint room, uint turn, NetEndpoint at) {
    PacketWriter w = packet_writer(zox_packet_hosted);
    packet_write_uint(&w, room);
    packet_write_uint(&w, turn);
    packet_write_endpoint(&w, at.ip, at.port);
    return w;
}

static inline NetHosted net_read_hosted(const PacketUpdate* update) {
    PacketReader r = packet_reader(update->data, update->size);
    packet_read_byte(&r);
    NetHosted said = { 0 };
    said.room = packet_read_uint(&r);
    said.turn = packet_read_uint(&r);
    said.at = packet_read_endpoint(&r, update->ip);
    said.sent_on = said.at.port != 0;
    if (!said.sent_on) {
        said.at.port = update->port;
    }
    said.ok = r.ok;
    return said;
}

// how many are to take over before one of a number
static uint net_turn_rank(ecs* world, const entity* peers, uint count, byte id) {
    uint rank = 0;
    for (uint i = 0; i < count; i++) {
        const byte other = zox_getv(peers[i], NetPeerId);
        rank += other != zox_net_host_peer && other < id;
    }
    return rank;
}

// a client goes on as its room's host: its socket, room id and peers stay
//  - the old host's connection is NetHostGone for a frame, so what came by it can be kept (sharing/net)
static void net_take_over(ecs* world, entity e, entity host, const entity* peers, uint count) {
    const byte id = zox_getv(e, NetPeerId);
    NetMissing missing = { 0 };
    if (!zox_has(host, NetClosed)) {
        add_to_NetMissing(&missing, ((NetEndpoint) { zox_getv(host, TargetNetAddress), zox_getv(host, TargetNetPort) }));
    }
    zox_set_ptr(e, NetMissing, missing);
    dispose_NetMissing(&missing);
    for (uint i = 0; i < count; i++) {
        if (zox_getv(peers[i], NetPeerId) == zox_net_host_peer) {
            zox_delete(peers[i]);
            continue;
        }
        add_net_journal(world, peers[i]);
        zox_setv(peers[i], NetLastSeen, zox_net_clock() - zox_net_quiet);      // not here till it's heard
    }
    zox_setv(e, NetRoomTurn, net_turn_next(zox_getv(e, NetRoomTurn), id));
    zox_setv(e, NetPeerId, zox_net_host_peer);
    zox_remove(e, NetHostLost);
    zox_remove(e, NetRoomsFound);
    zox_remove(e, NetJoined);
    zox_remove(e, NetPlayer);
    net_news(world, e, net_news_hosts);     // before it's a room: who saves it says more
    zox_add(e, NetRoom);
    zox_add(host, NetHostGone);     // after it's a room: who hears of this asks
    zox_log("[net] the host is gone, this one hosts the room from now, as its peer [%i] was", id);
}

// a joined net player goes on with another host, that it joins as it did the first
static void net_follow(ecs* world, entity e, NetEndpoint at, uint turn) {
    const entity connection = spawn_net_connection_quiet(world, at.ip, at.port);     // till it's welcomed
    zox_set_parent(world, connection, e);
    zox_setv(connection, NetLastSeen, zox_net_clock());
    zox_setv(e, NetRoomTurn, turn);
    net_send_join(world, e, at.ip, at.port, zox_getv(e, NetJoinSeed));
    zox_log("[net] the room goes on at [%i.%i.%i.%i:%i]", at.ip.x, at.ip.y, at.ip.z, at.ip.w, at.port);
}

// a net player whose room is gone before it had anything of it looks for rooms again
static void net_look_again(ecs* world, entity e, entity host, const entity* peers, uint count) {
    for (uint i = 0; i < count; i++) {
        zox_delete(peers[i]);
    }
    zox_add(host, NetHostGone);
    zox_set_parent(world, spawn_net_connection(world, ((byte4) { 0, 0, 0, 0 }), 0), e);
    zox_remove(e, NetHostLost);
    zox_remove(e, NetNotReady);
    zox_remove(e, NetJoined);
    zox_log("[net] the room is gone, looking for others");
    net_news(world, e, net_news_gone);
}

// a client's host is another from now. Its peers stay if that's one of them, else it's told of them again
static void net_change_host(ecs* world, entity e, entity host, const entity* peers, uint count, NetEndpoint at, uint turn) {
    const entity next = net_peer_at(world, peers, count, at.ip, at.port);
    for (uint i = 0; i < count; i++) {
        if (peers[i] == next) {
            zox_setv(next, NetPeerId, zox_net_host_peer);
        } else if (!next || zox_getv(peers[i], NetPeerId) == zox_net_host_peer) {
            zox_delete(peers[i]);
        }
    }
    zox_add(host, NetHostGone);
    if (zox_has(e, NetHostLost)) {
        zox_remove(e, NetHostLost);
    }
    net_follow(world, e, at, turn);
    net_news(world, e, net_news_other_host);
}

// a host that had taken over gives the room back to an earlier one: it tells its peers where that is, and follows it
static void net_give_up(ecs* world, entity e, const entity* peers, uint count, const NetHosted* to) {
    PacketWriter w = net_hosted_packet(to->room, to->turn, to->at);
    for (uint i = 0; i < count; i++) {
        for (byte j = 0; j < zox_net_goodbye_sends && zox_valid(peers[i]); j++) {
            net_send_packet(zox_getv(e, SocketLink), zox_getv(peers[i], TargetNetAddress), zox_getv(peers[i], TargetNetPort), &w);
        }
    }
    for (uint i = 0; i < count; i++) {
        zox_delete(peers[i]);
    }
    zox_setv(e, NetPeerId, (byte) zox_getv(e, NetRoomTurn));     // as it was before, till it's given another
    zox_remove(e, NetMissing);
    zox_remove(e, NetRoom);
    zox_add(e, NetRoomsFound);
    zox_add(e, NetPlayer);
    zox_add(e, NetJoined);
    net_follow(world, e, to->at, to->turn);
    net_news(world, e, net_news_other_host);
}

// a host that took over says so to those it doesn't hear, once a second
static void net_say_hosted(ecs* world, entity e, const entity* peers, uint count) {
    if (!zox_has(e, NetMissing) || zox_net_clock() - zox_getv(e, NetSaidTime) < zox_net_hosted_seconds) {
        return;
    }
    zox_setv(e, NetSaidTime, zox_net_clock());
    const int sock = zox_getv(e, SocketLink);
    PacketWriter w = net_hosted_packet(zox_getv(e, NetRoomId), zox_getv(e, NetRoomTurn), (NetEndpoint) { 0 });
    const NetMissing* missing = zox_get(e, NetMissing);
    for (int i = 0; i < missing->length; i++) {
        net_send_packet(sock, missing->value[i].ip, missing->value[i].port, &w);
    }
    for (uint i = 0; i < count; i++) {
        if (zox_valid(peers[i]) && zox_net_clock() - zox_getv(peers[i], NetLastSeen) >= zox_net_quiet) {
            net_send_packet(sock, zox_getv(peers[i], TargetNetAddress), zox_getv(peers[i], TargetNetPort), &w);
        }
    }
}

// one that's there, or that's lost to a host that took over
static void net_set_missing(ecs* world, entity e, NetEndpoint at, byte is) {
    if (!zox_has(e, NetMissing)) {
        return;
    }
    NetMissing* missing = zox_getm(e, NetMissing);
    for (int i = missing->length - 1; i >= 0; i--) {
        if (missing->value[i].port == at.port && byte4_equals(missing->value[i].ip, at.ip)) {
            remove_at_NetMissing(missing, i);
        }
    }
    if (is) {
        add_to_NetMissing(missing, at);
    }
}

// clients say something to each other now and then, so the firewalls between them let the next host's packets in
static void net_ping_fellows(ecs* world, entity e, int sock, const entity* peers, uint count) {
    if (zox_net_clock() - zox_getv(e, NetSaidTime) < zox_net_fellow_seconds) {
        return;
    }
    zox_setv(e, NetSaidTime, zox_net_clock());
    PacketWriter w = packet_writer(zox_packet_fellow);
    for (uint i = 0; i < count; i++) {
        if (zox_getv(peers[i], NetPeerId) != zox_net_host_peer) {
            net_send_packet(sock, zox_getv(peers[i], TargetNetAddress), zox_getv(peers[i], TargetNetPort), &w);
        }
    }
}

// a host's connection that's gone, a frame after
static void net_delete_gone(ecs* world, entity e) {
    zox_each_child(world, e, zox_id(NetHostGone), connection) {
        zox_delete(connection);
    }
}
