// Packets of a connection that go once: a lost one isn't sent again, a late one comes after a newer. Only sharing's go so (src/sharing/fun/moves.c):
//  another module's would need a kind first
//  - each says where its connection's journal was as it was put in: all said before it in the journal ends there or earlier. So who reads it
//    knows which of the two is newer, however late either comes
#define zox_net_loose_max (zox_net_packet_big - 5)      // what's left beside its type and that place

typedef struct {
    uint place;
    ushort size;
} NetLooseHead;

// puts one in, to go this frame or the next
byte net_put_loose(NetLoose* loose, const NetJournal* journal, const NetJournalSent* sent, const byte* data, int size) {
    if (size < 1 || size > zox_net_loose_max) {
        zox_loge("[net] a loose packet of [%i] bytes, at most [%i] go, not sent", size, zox_net_loose_max);
        return 0;
    }
    const NetLooseHead head = { .place = sent->value.acked + (uint) journal->length, .size = (ushort) size };
    const int at = loose->length, length = at + (int) sizeof(head) + size;
    resize_NetLoose(loose, length);
    if (loose->length != length) {
        return 0;
    }
    memcpy(loose->value + at, &head, sizeof(head));
    memcpy(loose->value + at + sizeof(head), data, size);
    return 1;
}

static void net_send_loose(int sock, byte4 ip, ushort port, NetLoose* loose) {
    NetLooseHead head;
    for (int at = 0; sock >= 0 && port && at < loose->length; at += (int) sizeof(head) + head.size) {
        memcpy(&head, loose->value + at, sizeof(head));
        byte packet[zox_net_packet_big];
        PacketWriter w = packet_writer(zox_packet_loose);
        packet_write_uint(&w, head.place);
        memcpy(packet, w.data, w.size);
        memcpy(packet + w.size, loose->value + at + sizeof(head), head.size);
        net_send_to(sock, ip, port, packet, w.size + head.size);
    }
    resize_NetLoose(loose, 0);
}

static void net_keep_loose(NetLooseHeard* loose, uint place, const byte* data, int size) {
    const NetLooseHead head = { .place = place, .size = (ushort) size };
    const int at = loose->length, length = at + (int) sizeof(head) + size;
    resize_NetLooseHeard(loose, length);
    if (loose->length == length) {
        memcpy(loose->value + at, &head, sizeof(head));
        memcpy(loose->value + at + sizeof(head), data, size);
    }
}

// the next that came this frame, from *at, 0 to begin with. 0 past the last
byte net_next_loose(const NetLooseHeard* loose, int* at, uint* place, PacketReader* packet) {
    NetLooseHead head;
    if (*at >= loose->length) {
        return 0;
    }
    memcpy(&head, loose->value + *at, sizeof(head));
    *place = head.place;
    *packet = (PacketReader) { .data = loose->value + *at + sizeof(head), .size = head.size, .ok = 1 };
    *at += (int) sizeof(head) + head.size;
    return 1;
}
