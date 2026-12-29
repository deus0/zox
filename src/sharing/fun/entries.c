// What peers say to each other. Each is whole, and they come in the order they went
enum {
    share_entry_open = 1,       // tell me
    share_entry_names,          // names and their numbers (trees_take_names)
    share_entry_tree,           // a thing comes (trees_replay)
    share_entry_changes,        // [thing's number][its changes] (trees_apply_patch)
    share_entry_gone            // [thing's number]
};

enum {
    share_entry_max = 0xfff0,           // the biggest: a journal's takes 64 kB
    share_waiting_max = 256 * 1024      // with more than this on its way, a peer's told no more till it's there
};

// a peer's sharing, 0 if it has none
static share_peer* share_peer_of(ecs* world, entity e) {
    const SharePeer* peer = zox_alive(e) ? zox_get(e, SharePeer) : NULL;
    return peer ? peer->value : NULL;
}

enum { share_header_size = 9 };         // [size 4][place 4][kind]

// - place: where in the journal one that came ended, or a packet's was as it was made. 0 for what's to go
static byte share_put_at(trees_buffer* to, uint place, byte kind, const byte* data, size_t size) {
    const size_t before = to->length;
    const byte header[share_header_size] = { size & 0xff, (size >> 8) & 0xff, (size >> 16) & 0xff, (size >> 24) & 0xff,
        place & 0xff, (place >> 8) & 0xff, (place >> 16) & 0xff, place >> 24, kind };
    if (trees_put(to, header, sizeof(header)) && (!size || trees_put(to, data, size))) {
        return 1;
    }
    to->length = before;
    return 0;
}

static byte share_put(trees_buffer* to, byte kind, const byte* data, size_t size) {
    return share_put_at(to, 0, kind, data, size);
}

static uint share_entry_place(const trees_cursor* entry) {
    const byte* place = entry->next - 5;
    return place[0] | ((uint) place[1] << 8) | ((uint) place[2] << 16) | ((uint) place[3] << 24);
}

// the next entry of some, from *at, 0 to begin with. 0 past the last
byte share_next_entry(const trees_buffer* entries, size_t* at, byte* kind, trees_cursor* entry) {
    if (entries->length - *at < share_header_size) {
        return 0;
    }
    const byte* header = entries->data + *at;
    const size_t size = header[0] | ((size_t) header[1] << 8) | ((size_t) header[2] << 16) | ((size_t) header[3] << 24);
    if (size > entries->length - *at - share_header_size) {
        return 0;
    }
    *kind = header[share_header_size - 1];
    *entry = (trees_cursor) { .next = header + share_header_size, .remaining = size };
    *at += share_header_size + size;
    return 1;
}

// one that came to a peer's connection, its kind first: read at the frame's end
void share_heard(ecs* world, entity e, share_peer* peer, uint place, const byte* data, size_t size) {
    if (size) {
        share_put_at(&peer->in, place, data[0], data + 1, size - 1);
        zox_add(e, ShareHearing);
    }
}

// asks a peer to tell what it shares, from when there's a world to put it in
void share_open(ecs* world, entity e) {
    share_peer* peer = share_peer_of(world, e);
    if (peer && !peer->opened) {
        peer->opened = 1;
        share_put(&peer->out, share_entry_open, NULL, 0);
    }
}
