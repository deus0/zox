#include "packet_send.c"
#include "packet_recieve.c"
#include "socket.c"
#include "queue.c"
#include "connect.c"
#include "room.c"
#include "client.c"
#include "journal.c"

void zoxd_systems_networking(ecs* world) {
    zox_system(
        socket_system,
        zoxp_update,
        [in] networking.NetPort,
        [out] networking.SocketLink
    );
    zox_system(
        packet_recieve_system,
        zoxp_update,
        [in] networking.SocketLink,
        [out] networking.PacketQueue,
        [out] networking.ReliableQueue,
        [out] networking.NetReceived,
        [out] networking.NetSegments,
        [none] networking.PacketReciever,
    );
    // after a barrier: a room's segments are put in it by another worker than its connections' (tst network_journal)
    zox_system(
        net_journal_receive_system,
        zoxp_queue_process,
        [in] networking.SocketLink(up),
        [in] networking.NetSegments(up),
        [in] networking.TargetNetAddress,
        [in] networking.TargetNetPort,
        [out] networking.NetJournal,
        [out] networking.NetJournalSent,
        [out] networking.NetEntries,
        [out] networking.NetJournalHeard,
        [out] networking.NetLooseHeard
    );
    zox_system(
        net_journal_send_system,
        zoxp_update,
        [in] networking.SocketLink(up),
        [in] networking.TargetNetAddress,
        [in] networking.TargetNetPort,
        [in] networking.NetJournal,
        [out] networking.NetJournalSent,
        [out] networking.NetLoose
    );
    zox_system(
        reliable_resend_system,
        zoxp_update,
        [in] networking.SocketLink,
        [out] networking.ReliableQueue
    );
    zox_system(
        packet_queue_system,
        zoxp_update,
        [out] PacketQueue,
    );
    zox_system_1(
        net_connect_system,
        zoxp_spawn, // zoxp_update,
        [in] networking.SocketLink,
        [in] networking.PacketQueue,
        [none] networking.PacketReciever,
    );
    // main thread: they spawn peers (joins, peers heard of)
    zox_system_1(
        net_room_system,
        zoxp_spawn,
        [in] networking.SocketLink,
        [in] networking.PacketQueue,
        [in] networking.NetRoomId,
        [out] networking.ReliableQueue,
        [out] networking.NetSequence,
        [out] networking.NetTick,
        [out] networking.NetSendTime,
        [none] networking.NetRoom
    );
    zox_system_1(
        net_client_system,
        zoxp_spawn,
        [in] networking.SocketLink,
        [in] networking.PacketQueue,
        [out] networking.NetPeerId,
        [out] networking.NetTick,
        [out] networking.NetSendTime,
        [out] networking.NetRoomsFound,
        [none] networking.NetPlayer
    );
    // Testing
    zox_system(
        fake_packet_send_system,
        zoxp_update,
        [in] networking.TargetNetAddress,
        [in] networking.TargetNetPort,
        [none] networking.PacketSender
    );
}