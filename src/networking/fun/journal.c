// A connection's journal: entries, [kind][size 2][bytes], in the order they were put in
//  - they go as one run of bytes, cut into packets wherever one is full, so a packet holds many small ones and a big one takes many
//  - the other side says how many bytes it's had in order. What's lost holds back what's after it till it's sent again
//  - an entry is there to read for one frame (net_next_entry), in every system that runs once a frame
#define zox_net_segment_max (zox_net_packet_big - 5)    // what's left beside a packet's type and where its bytes go
#define zox_net_journal_ahead (16 * zox_net_segment_max)    // no more than this is out unanswered, a big join isn't one burst

static void net_journal_drop(byte* value, int length, int size) {
    memmove(value, value + size, length - size);
}

// room for an entry at a journal's end, NULL if it's too big for one
byte* net_put_entry(NetJournal* journal, byte kind, int size) {
    if (size < 0 || size > 0xffff) {
        zox_loge("[net] an entry [%i] of [%i] bytes is too big, not sent", kind, size);
        return NULL;
    }
    const int at = journal->length;
    resize_NetJournal(journal, at + 3 + size);
    if (journal->length != at + 3 + size) {
        return NULL;
    }
    byte* entry = journal->value + at;
    entry[0] = kind;
    entry[1] = size & 0xff;
    entry[2] = size >> 8;
    return entry + 3;
}

// something said or asked, once: by a peer's id, of a type a module registered (zox_net_register_packet), its bytes the module's own
//  - the caller's system has [out] networking.NetJournal, or it's outside the systems
byte net_say(ecs* world, entity connection, byte by, byte type, const void* data, int size) {
    if (!zox_valid(connection) || !zox_has(connection, NetJournal)) {
        return 0;
    }
    byte* entry = net_put_entry(zox_getm(connection, NetJournal), zox_net_entry_said, 2 + size);
    if (!entry) {
        return 0;
    }
    entry[0] = by;
    entry[1] = type;
    memcpy(entry + 2, data, size);
    return 1;
}

// how many bytes of these are whole entries
static int net_whole_entries(const byte* value, int length) {
    int at = 0;
    while (length - at >= 3) {
        const int end = at + 3 + (value[at + 1] | (value[at + 2] << 8));
        if (end > length) {
            break;
        }
        at = end;
    }
    return at;
}

// the next entry that came to a connection this frame, from *at, 0 to begin with. 0 past the last
byte net_next_entry(const NetEntries* entries, const NetJournalHeard* heard, int* at, byte* kind, PacketReader* entry) {
    if (*at >= heard->value.ready) {
        return 0;
    }
    const byte* value = entries->value + *at;
    const int size = value[1] | (value[2] << 8);
    *kind = value[0];
    *entry = (PacketReader) { .data = value + 3, .size = size, .ok = 1 };
    *at += 3 + size;
    return 1;
}

// where the last entry read ends, in all of the bytes that came: at is as net_next_entry left it
static inline uint net_entry_place(const NetEntries* entries, const NetJournalHeard* heard, int at) {
    return heard->value.heard - (uint) (entries->length - at);
}

// a journal or loose packet, kept for its connection to take (net_journal_receive_system)
static void net_keep_segment(NetSegments* segments, byte4 ip, ushort port, const byte* data, int size) {
    const NetSegment from = { .ip = ip, .port = port, .size = (ushort) size };
    const int at = segments->length, length = at + (int) sizeof(from) + size;
    resize_NetSegments(segments, length);
    if (segments->length == length) {
        memcpy(segments->value + at, &from, sizeof(from));
        memcpy(segments->value + at + sizeof(from), data, size);
    }
}
