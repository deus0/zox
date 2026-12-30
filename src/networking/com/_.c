zox_tag(Packet);
zox_tag(NetConnection);
zox_tag(NetRoom);
zox_tag(NetPlayer);
zox_tag(PacketReciever);
zox_tag(PacketSender);
zox_tag(NetPeer);           // another player in a room: on the host a client's connection, on a client one it heard of
zox_tag(NetJoined);         // a client's net player, welcomed into a room
zox_tag(NetLink);           // a player and its room (hosting) or net player (browsing, joined), linked both ways
zox_tag(NetTransformLink);  // a room or net player -> what it streams (its player's character, in a game)
zox_tag(NetHosting);        // a player hosting: its room opens once its game plays (games/net)
zoxc_byte4(NetAddress);
zoxc_byte4(TargetNetAddress);
zoxc_int(NetPort);
zoxc_int(TargetNetPort);
zoxc_int(SocketLink);
zoxc_ushort(NetSequence);   // the next reliable packet's sequence number
zoxc_byte(NetPeerId);       // a peer's id in its room (zox_net_host_peer the host), a client's own once welcomed
zoxc_uint(NetRoomId);       // a room's random id, so a host heard on two addresses is listed once
zoxc_uint(NetRoomTurn);     // which of a room's hosts it has, 0 the first (fun/takeover.c)
zoxc_uint(NetTick);         // the newest transform's tick: received (older ones are stale), or sent
zoxc_double(NetLastSeen);   // when a peer, room or host was last heard (zox_net_clock)
zoxc_double(NetSendTime);   // when it last sent its transform, or a discover
zoxc_double(NetSaidTime);   // when a host that took over last said so, or a client something to the others (zox_net_clock)
zoxc_double(NetHostLost);   // on a net player whose host is gone: since when
zoxc_lint(NetJoinSeed);     // what it joined with, and joins the next host with
zox_tag(NetNotReady);       // on a joined net player with nothing to host yet, its world is still loading (games/net): passed over as the host goes
zoxc_uint(NetJoinNumber);   // on a host's peer: which of its joins that was, 0 none yet, it came with the room (fun/takeover.c)
zox_tag(NetClosed);         // a host connection whose host said it leaves
zox_tag(NetHostGone);       // a host's connection that's over: deleted the next frame
zoxc_byte(NetNews);         // on a player, what it's to be told of its room (net_news_*), set each time
zoxc_float3(NetPosition);   // a peer's streamed position, its body follows it
zoxc_float4(NetRotation);   // and rotation
zoxc_byte(NetOnGround);     // whether that stands on the ground, as its own machine has it: on what's streamed, and heard on a peer
zoxc_arrayd(PacketData, byte);
#include "socket_link.c"
#include "packet_queue.c"
#include "journal.c"

// a room a client heard of (zox_packet_room): where it is, its id, how many play in it, when it was last heard
typedef struct {
    byte4 ip;
    int port;
    uint id;
    uint turn;
    byte players;
    double seen;
    char name[zox_net_room_name_max + 1];
} NetRoomInfo;
zoxc_arrayd(NetRoomsFound, NetRoomInfo);    // a browsing net player's, till each goes quiet

enum {
    net_news_hosts = 1,         // the host is gone, it hosts the room now
    net_news_other_host = 2,    // another does
    net_news_kept = 3,          // and what it hosts is saved from now on (games/net)
    net_news_not_kept = 4,      // or can't be
    net_news_gone = 5           // the room is gone before anything came of it: its player looks for others
};

typedef struct {
    byte4 ip;
    int port;
} NetEndpoint;
zoxc_arrayd(NetMissing, NetEndpoint);       // on a room that was taken over: who was in it and isn't heard

// what a zox_packet_hosted says
typedef struct {
    uint room;
    uint turn;
    byte sent_on;       // another says it for that host
    byte ok;
    NetEndpoint at;
} NetHosted;

void zoxd_components_networking(ecs* world) {
    zoxd_tag(Packet);
    zoxd_tag(NetConnection);
    zoxd_tag(NetRoom);
    zoxd_tag(NetPlayer);
    zoxd_tag(PacketReciever);
    zoxd_tag(PacketSender);
    zoxd_tag(NetPeer);
    zoxd_arrayd(NetRoomsFound);
    zoxd_tag(NetJoined);
    zoxd_nf_link(NetLink);
    zoxd_nf_link(NetTransformLink);
    zoxd_tag(NetHosting);
    zoxd(NetAddress);
    zoxd(TargetNetAddress);
    zoxd_int(NetPort);
    zoxd_int(TargetNetPort);
    zoxd_ushort(NetSequence);
    zoxd_byte(NetPeerId);
    zoxd_uint(NetRoomId);
    zoxd_uint(NetRoomTurn);
    zoxd_uint(NetTick);
    zoxd_double(NetLastSeen);
    zoxd_double(NetSendTime);
    zoxd_double(NetSaidTime);
    zoxd_double(NetHostLost);
    zoxd_lint(NetJoinSeed);
    zoxd_tag(NetNotReady);
    zoxd_uint(NetJoinNumber);
    zoxd_tag(NetClosed);
    zoxd_tag(NetHostGone);
    zoxd_byte(NetNews);
    zoxd_arrayd(NetMissing);
    zoxd_float3(NetPosition);
    zoxd_float4(NetRotation);
    zoxd_byte(NetOnGround);
    zoxd(NetReceived);
    zoxd_arrayd(PacketData);
    zoxd_dest(SocketLink);
    zoxd_queue(PacketQueue);
    zoxd_queue(ReliableQueue);
    zoxd_arrayd(NetJournal);
    zoxd_arrayd(NetEntries);
    zoxd_arrayd(NetLoose);
    zoxd_arrayd(NetLooseHeard);
    zoxd_arrayd(NetSegments);
    zoxd(NetJournalSent);
    zoxd(NetJournalHeard);
    zoxd_byte(NetSaidType);
}
