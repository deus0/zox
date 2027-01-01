/*
 * +------------------------------------------------------------------+
 * | Zox Module: Games Net                                            |
 * |                                                                  |
 * |  Hosting a game - Its realm sent to peers - A joined game        |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  A game in a room, on networking's rooms:
 *
 *      - a hosting player's room opens once its game plays (NetHosting), named as its realm, in its realm
 *      - each peer joining is sent the realm's seed and height (zox_packet_realm, reliable)
 *      - a client's game loads that realm, not saved (it has no folder)
 *      - a client that takes the room over keeps it from then on, in a folder of its own (eve/_.c)
 *      - the game's end leaves the room (a host closes it)
 *
 *  Off with zox_disable_net.
 */
#include "com/_.c"

byte zox_packet_realm = 0;  // reliable [type][seq][realm seed 8] [its height]

// the realm a player's game is in, 0 if none
static inline entity net_player_realm(ecs* world, entity player) {
    const entity game = zox_valid(player) ? zox_get_link(world, player, GameLink) : 0;
    return zox_valid(game) ? zox_get_link(world, game, RealmLink) : 0;
}

// each peer joining a hosted game is sent its realm (a peer spawned this frame is there next)
void net_realm_send_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SocketLink);
    zox_sys_out(ReliableQueue);
    zox_sys_out(NetSequence);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SocketLink, socket);
        zox_sys_o(ReliableQueue, reliables);
        zox_sys_o(NetSequence, sequence);
        const entity realm = net_player_realm(world, zox_get_link(world, e, NetLink));
        if (socket->value < 0 || !zox_valid(realm)) {
            continue;
        }
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, e, peers, zox_net_peers_max);
        for (uint j = 0; j < count; j++) {
            if (zox_has(peers[j], NetRealmSent)) {
                continue;
            }
            PacketWriter w = packet_writer_reliable(zox_packet_realm);
            packet_write_lint(&w, zox_getv(realm, Seed));
            packet_write_byte(&w, realm_world_height(world, realm));
            packet_write_byte(&w, zox_has(realm, WorldBlockTrees));
            net_send_reliable(socket->value, reliables, sequence, zox_getv(peers[j], TargetNetAddress),
                zox_getv(peers[j], TargetNetPort), &w);
            zox_add(peers[j], NetRealmSent);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_realm_send_system);

// a client's game loads the realm its room sent, a player's net player (not a test's)
void net_join_game_event(ecs* world, entity net_player) {
    const entity player = zox_valid(net_player) ? zox_get_link(world, net_player, NetLink) : 0;
    const entity game = zox_valid(player) ? zox_get_link(world, player, GameLink) : 0;
    if (!zox_valid(game) || zox_getv(game, GameState) != zox_game_none) {
        return;
    }
    // the realm can come with the welcome, in one frame: it waits for it
    if (!zox_has(net_player, NetJoined)) {
        delay_event(world, &net_join_game_event, net_player, 0.05);
        return;
    }
    const entity realm = spawn_realm(world, game, zox_getv(net_player, Seed));
    realm_copy_choices(world, net_player, realm);
    zox_set_parent(world, net_player, realm);   // its peers, and what stands for them, go with the realm
    zox_setv(game, GameStateTarget, zox_game_load_start);
}

// a client hears its room's realm: its game loads it (outside the systems, it spawns a realm)
//  - from its host whether welcomed yet or not: the welcome's NetJoined isn't there till the frame's merge, and both
//      can be read in one frame (its ack sent, never again)
//  - main thread: it spawns the delayed event
void net_realm_receive_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PacketQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PacketQueue, queue);
        const entity host = net_host_connection(world, e);
        if (!zox_valid(host)) {
            continue;
        }
        for (size_t j = 0; j < queue->count; j++) {
            const PacketUpdate* update = &queue->ptr[j];
            if (update->state != zox_packet_queue_process || update->type != zox_packet_realm ||
                !net_endpoint_is(world, host, update->ip, (int) update->port))
            {
                continue;
            }
            PacketReader r = packet_reader(update->data, update->size);
            packet_read_byte(&r);
            packet_read_ushort(&r);
            const lint seed = packet_read_lint(&r);
            const byte height = packet_read_byte(&r);
            const byte block_trees = packet_read_byte(&r);
            if (!r.ok || height < world_height_min || zox_has(e, Seed)) {
                continue;   // broken, or had already
            }
            zox_setv(e, Seed, seed);
            zox_setv(e, WorldHeight, height);
            if (block_trees) {
                zox_add(e, WorldBlockTrees);
            }
            zox_logv("[net] the room's realm seed [%lld]", (long long) seed);
            if (zox_valid(zox_get_link(world, e, NetLink))) {
                delay_event(world, &net_join_game_event, e, 0);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(net_realm_receive_system);

#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_gamesnet(ecs* world) {
    zox_module(gamesnet);
    zox_components_games_net(world);
    zox_packet_realm = zox_net_register_packet("realm", 1);
    zox_systems_games_net(world);
    zox_events_gamesnet(world);
#ifdef zox_tests
    zox_tsts_gamesnet();
#endif
}
