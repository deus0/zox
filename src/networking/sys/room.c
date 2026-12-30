// a peer joined this frame: its children aren't there till the merge, so the frame's joins are kept here too
typedef struct {
    entity e;
    byte id;
    lint seed;
    byte4 ip;
    int port;
} NetJoining;

// one past the highest there, so the lowest has been in the room longest (fun/takeover.c). With 255 taken the lowest that's free, 0 if none is
static inline byte net_free_peer_id(ecs* world, const entity* peers, uint count, const NetJoining* joins, uint joins_count) {
    byte taken[256] = { 1 };
    int highest = 0;
    for (uint i = 0; i < count + joins_count; i++) {
        const byte id = i >= count ? joins[i - count].id : zox_valid(peers[i]) ? zox_getv(peers[i], NetPeerId) : 0;
        taken[id] = 1;
        highest = int_max(highest, id);
    }
    if (highest < 255) {
        return (byte) (highest + 1);
    }
    int id = 0;
    while (id < 256 && taken[id]) {
        id++;
    }
    return id < 256 ? (byte) id : 0;
}

// a peer leaves (asked, or gone quiet): the others are told, it's deleted (its body with it, NetPeerLink)
static inline void net_room_remove_peer(ecs* world, int sock, ReliableQueue* reliables, NetSequence* sequence,
    entity* peers, uint count, uint index)
{
    const entity peer = peers[index];
    const byte id = zox_getv(peer, NetPeerId);
    peers[index] = 0;
    for (uint k = 0; k < count; k++) {
        if (zox_valid(peers[k])) {
            PacketWriter w = packet_writer_reliable(zox_packet_peer_left);
            packet_write_byte(&w, id);
            net_send_reliable(sock, reliables, sequence, zox_getv(peers[k], TargetNetAddress),
                zox_getv(peers[k], TargetNetPort), &w);
        }
    }
    zox_delete(peer);
}

// a host's room: answers discovers, welcomes joins, relays transforms between its peers and sends its own
//  (what it streams, NetTransformLink), pings when it has none
//  - main thread: it spawns a peer for each client joining
void net_room_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SocketLink);
    zox_sys_in(PacketQueue);
    zox_sys_in(NetRoomId);
    zox_sys_out(ReliableQueue);
    zox_sys_out(NetSequence);
    zox_sys_out(NetTick);
    zox_sys_out(NetSendTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SocketLink, socket);
        zox_sys_i(PacketQueue, queue);
        zox_sys_i(NetRoomId, room_id);
        zox_sys_o(ReliableQueue, reliables);
        zox_sys_o(NetSequence, sequence);
        zox_sys_o(NetTick, tick);
        zox_sys_o(NetSendTime, send_time);
        if (socket->value < 0) {
            continue;
        }
        net_delete_gone(world, e);
        const int sock = socket->value;
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, e, peers, zox_net_peers_max);
        NetJoining joins[8];
        uint joins_count = 0;
        byte gave_up = 0;
        // what the host streams, its character in a game (NetTransformLink)
        const entity host_character = net_transform_of(world, e);
        const float3 host_position = zox_valid(host_character) ? zox_getv(host_character, Position3D) : float3_zero;
        const float4 host_rotation = zox_valid(host_character) ? zox_getv(host_character, Rotation3D) : float4_identity;
        for (size_t j = 0; j < queue->count && !gave_up; j++) {
            const PacketUpdate* update = &queue->ptr[j];
            if (update->state != zox_packet_queue_process) {
                continue;
            }
            const byte4 ip = update->ip;
            const int port = (int) update->port;
            const entity from = net_peer_at(world, peers, count, ip, port);
            // what a client says to another, or a host, isn't said to its host
            if (from && update->type != zox_packet_fellow && update->type != zox_packet_hosted) {
                zox_setv(from, NetLastSeen, zox_net_clock());
            }
            PacketReader r = packet_reader(update->data, update->size);
            packet_read_byte(&r);
            if (update->type == zox_packet_discover) {
                const byte version = packet_read_byte(&r);
                if (!r.ok || version != zox_net_version) {
                    continue;
                }
                PacketWriter w = packet_writer(zox_packet_room);
                packet_write_byte(&w, zox_net_version);
                packet_write_uint(&w, room_id->value);
                packet_write_uint(&w, zox_getv(e, NetRoomTurn));
                packet_write_byte(&w, (byte) (count + joins_count + 1));
                packet_write_text(&w, zox_has(e, ZoxName) ? zox_get(e, ZoxName)->value : "", zox_net_room_name_max);
                net_send_packet(sock, ip, port, &w);
            } else if (update->type == zox_packet_join) {
                packet_read_ushort(&r);
                const lint seed = packet_read_lint(&r);
                const uint number = packet_read_uint(&r);
                if (!r.ok) {
                    continue;
                }
                // joined before (its welcome was lost, or it rejoined): welcomed again as itself
                byte id = from ? zox_getv(from, NetPeerId) : 0;
                for (uint k = 0; k < joins_count && !id; k++) {
                    if (joins[k].port == port && byte4_equals(joins[k].ip, ip)) {
                        id = joins[k].id;
                    }
                }
                byte is_new = 0, begins = !id;
                if (from && net_joins_again(world, from, number)) {
                    // what was said between them begins again. The others have it still
                    begins = 1;
                    for (uint k = 0; k < count; k++) {
                        if (peers[k] == from && seed == zox_getv(from, Seed)) {
                            peers[k] = 0;
                            zox_delete(from);
                        } else if (peers[k] == from) {      // as another
                            id = 0;
                            net_room_remove_peer(world, sock, reliables, sequence, peers, count, k);
                        }
                    }
                }
                if (begins) {
                    is_new = !id;
                    id = id ? id : net_free_peer_id(world, peers, count, joins, joins_count);
                    if (!id || joins_count >= 8) {
                        zox_logw("[net] room full, [%i.%i.%i.%i:%i] can't join", ip.x, ip.y, ip.z, ip.w, port);
                        continue;
                    }
                    const entity peer = spawn_net_peer(world, e, id, seed, ip, port);
                    zox_setv(peer, NetJoinNumber, number);
                    joins[joins_count++] = (NetJoining) { peer, id, seed, ip, port };
                    net_set_missing(world, e, (NetEndpoint) { ip, port }, 0);
                }
                PacketWriter welcome = packet_writer_reliable(zox_packet_welcome);
                packet_write_byte(&welcome, id);
                packet_write_uint(&welcome, zox_net_protocol_hash());
                packet_write_uint(&welcome, room_id->value);
                packet_write_uint(&welcome, zox_getv(e, NetRoomTurn));
                net_send_reliable(sock, reliables, sequence, ip, port, &welcome);
                // who's here: the host, then the others
                if (zox_valid(host_character)) {
                    const lint host_seed = zox_has(host_character, Seed) ? zox_getv(host_character, Seed) : 0;
                    PacketWriter w = net_peer_packet(zox_net_host_peer, host_seed, host_position,
                        host_rotation, ((byte4) { 0, 0, 0, 0 }), 0);
                    net_send_reliable(sock, reliables, sequence, ip, port, &w);
                }
                for (uint k = 0; k < count; k++) {
                    if (!zox_valid(peers[k]) || peers[k] == from) {
                        continue;
                    }
                    PacketWriter w = net_peer_here_packet(world, peers[k]);
                    net_send_reliable(sock, reliables, sequence, ip, port, &w);
                    // and they hear of it
                    if (is_new) {
                        PacketWriter w2 = net_peer_packet(id, seed, host_position, float4_identity, ip, port);
                        net_send_reliable(sock, reliables, sequence, zox_getv(peers[k], TargetNetAddress),
                            zox_getv(peers[k], TargetNetPort), &w2);
                    }
                }
                for (uint k = 0; k < joins_count; k++) {
                    if (joins[k].id == id) {
                        continue;
                    }
                    PacketWriter w = net_peer_packet(joins[k].id, joins[k].seed, host_position, float4_identity,
                        joins[k].ip, joins[k].port);
                    net_send_reliable(sock, reliables, sequence, ip, port, &w);
                    if (!is_new) {
                        continue;
                    }
                    PacketWriter w2 = net_peer_packet(id, seed, host_position, float4_identity, ip, port);
                    net_send_reliable(sock, reliables, sequence, joins[k].ip, joins[k].port, &w2);
                }
                if (dbg_log) {
                    zox_log("[net] peer [%i] joined from [%i.%i.%i.%i:%i]", id, ip.x, ip.y, ip.z, ip.w, port);
                }
            } else if (update->type == zox_packet_transform) {
                byte id;
                uint peer_tick;
                float3 position;
                float4 rotation;
                byte on_ground;
                // only a peer's own: from its endpoint, with its id
                if (!from || !net_read_transform(update, &id, &peer_tick, &position, &rotation, &on_ground) ||
                    id != zox_getv(from, NetPeerId))
                {
                    continue;
                }
                if (peer_tick <= zox_getv(from, NetTick)) {
                    continue;   // stale: one sent after it came first
                }
                net_peer_moved(world, from, peer_tick, position, rotation, on_ground);
                // to the others, as it came
                for (uint k = 0; k < count; k++) {
                    if (zox_valid(peers[k]) && peers[k] != from) {
                        net_send_to(sock, zox_getv(peers[k], TargetNetAddress), zox_getv(peers[k], TargetNetPort),
                            update->data, update->size);
                    }
                }
            } else if (update->type == zox_packet_hosted) {
                // another hosts this room too: the later one gives up
                const NetHosted said = net_read_hosted(update);
                const uint turn = zox_getv(e, NetRoomTurn);
                if (!said.ok || said.room != room_id->value || said.turn == turn) {
                    continue;
                }
                if (said.turn < turn) {
                    net_give_up(world, e, peers, count, &said);
                    gave_up = 1;
                } else {
                    PacketWriter w = net_hosted_packet(room_id->value, turn, (NetEndpoint) { 0 });
                    net_send_packet(sock, ip, port, &w);
                }
            } else if (update->type == zox_packet_leave) {
                for (uint k = 0; k < count; k++) {
                    if (peers[k] == from && from) {
                        net_room_remove_peer(world, sock, reliables, sequence, peers, count, k);
                    }
                }
            }
        }
        if (gave_up) {
            continue;
        }
        // gone quiet: left without saying (closed, crashed)
        for (uint k = 0; k < count; k++) {
            if (zox_valid(peers[k]) && zox_net_clock() - zox_getv(peers[k], NetLastSeen) > zox_net_peer_timeout) {
                zox_logv("[net] peer [%i] timed out", zox_getv(peers[k], NetPeerId));
                net_set_missing(world, e, (NetEndpoint) { zox_getv(peers[k], TargetNetAddress), zox_getv(peers[k], TargetNetPort) }, 1);
                net_room_remove_peer(world, sock, reliables, sequence, peers, count, k);
            }
        }
        net_say_hosted(world, e, peers, count);
        // no character to stream (respawning, a room without a game): a ping a second, so its peers keep it
        if (!zox_valid(host_character) && zox_current_time - send_time->value >= 1.0) {
            send_time->value = zox_current_time;
            PacketWriter w = packet_writer(zox_packet_ping);
            for (uint k = 0; k < count; k++) {
                if (zox_valid(peers[k])) {
                    net_send_packet(sock, zox_getv(peers[k], TargetNetAddress), zox_getv(peers[k], TargetNetPort), &w);
                }
            }
        }
        // the host's own transform, to every peer
        if (zox_valid(host_character) && zox_current_time - send_time->value >= 1.0 / zox_net_transform_rate) {
            send_time->value = zox_current_time;
            tick->value++;
            PacketWriter w = net_transform_packet(zox_net_host_peer, tick->value, host_position, host_rotation,
                net_stands(world, host_character));
            for (uint k = 0; k < count; k++) {
                if (zox_valid(peers[k])) {
                    net_send_packet(sock, zox_getv(peers[k], TargetNetAddress), zox_getv(peers[k], TargetNetPort), &w);
                }
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(net_room_system);
