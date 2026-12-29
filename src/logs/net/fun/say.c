// What's said, from a player to its room and into the logs of everyone there
//  - text from another machine is only ever text: cut to its length, its unprintable characters dropped, and shown

// keeps the characters the font has, returns how many are left
static int chat_clean(char* text) {
    int length = 0;
    for (const char* c = text; *c; c++) {
        if (*c >= ' ' && *c <= '~') {
            text[length++] = *c;
        }
    }
    text[length] = 0;
    return length;
}

// whether one can say another now, counted if so: one each chat_seconds, a few at once after being quiet
static byte chat_allowed(ecs* world, entity e) {
    ChatTime* paid = zox_getm(e, ChatTime);
    const double now = zox_net_clock(), next = (paid->value > now ? paid->value : now) + chat_seconds;
    if (next > now + chat_burst) {
        return 0;
    }
    paid->value = next;
    return 1;
}

// in a player's log, a long one over a few lines
static void chat_log(ecs* world, entity player, const char* name, const char* text) {
    const entity character = zox_get_link(world, player, CharacterLink);
    char said[chat_name_max + chat_text_max + 3], line[chat_columns + 1];
    snprintf(said, sizeof(said), "%.*s: %s", chat_name_max, name, text);
    for (const char* at = said; *at;) {
        int size = (int) strlen(at);
        if (size > chat_columns) {
            size = chat_columns;
            while (size && at[size] != ' ') {
                size--;
            }
            size = size ? size : chat_columns;      // one word fills it
        }
        snprintf(line, sizeof(line), "%.*s", size, at);
        game_log_add(world, character, zox_id(GameLogChat), line, 0);
        at += size;
        at += strspn(at, " ");
    }
}

// in the log of each player on this machine, a split screen's too: who said it reads it as theirs
static void chat_show(ecs* world, entity player, entity speaker, const char* name, const char* text) {
    const entity game = zox_get_link(world, player, GameLink);
    if (!zox_valid(game)) {
        chat_log(world, player, player == speaker ? "You" : name, text);
        return;
    }
    zox_each_child(world, game, zox_id(Player), other) {
        chat_log(world, other, other == speaker ? "You" : name, text);
    }
}

// into a connection's journal, as the peer of an id
static void chat_send(ecs* world, entity to, byte id, const char* text) {
    net_say(world, to, id, zox_getv(zox_id(GameLogChat), NetSaidType), text, (int) strlen(text));
}

// a host's to every peer but the one who said it
static void chat_send_peers(ecs* world, entity room, entity speaker, byte id, const char* text) {
    entity peers[zox_net_peers_max];
    const uint count = net_peers(world, room, peers, zox_net_peers_max);
    for (uint i = 0; i < count; i++) {
        if (peers[i] != speaker) {
            chat_send(world, peers[i], id, text);
        }
    }
}

// a player says a line, to its room if it's in one. 0 if it has said too much just now
byte chat_say(ecs* world, entity player, const char* typed) {
    char text[chat_text_max + 1], name[64];
    snprintf(text, sizeof(text), "%s", typed);
    if (!chat_clean(text)) {
        return 1;
    }
    if (!chat_allowed(world, player)) {
        return 0;
    }
    const entity link = net_room_of(world, player);
    if (link && zox_has(link, NetRoom)) {
        chat_send_peers(world, link, 0, zox_net_host_peer, text);
    } else if (link) {
        chat_send(world, net_host_connection(world, link), zox_getv(link, NetPeerId), text);
    }
    const entity character = zox_get_link(world, player, CharacterLink);
    generate_name(zox_valid(character) && zox_has(character, Seed) ? (uint) zox_getv(character, Seed) : 0, name);
    chat_show(world, player, player, name, text);
    return 1;
}

// one that came: from a peer to its host, sent on as that peer whoever it says it is, or from a client's host
static void chat_receive(ecs* world, entity connection, PacketReader* r) {
    const byte id = packet_read_byte(r), type = packet_read_byte(r);
    if (!r->ok || type != zox_getv(zox_id(GameLogChat), NetSaidType)) {
        return;     // another module's
    }
    char text[chat_text_max + 1], name[64] = "Someone";
    snprintf(text, sizeof(text), "%.*s", r->size - r->at, (const char*) r->data + r->at);
    if (!chat_clean(text)) {
        return;
    }
    const entity e = zox_get_parent(world, connection);     // its room or net player
    entity peers[zox_net_peers_max];
    const uint count = net_peers(world, e, peers, zox_net_peers_max);
    entity speaker;
    if (zox_has(e, NetRoom)) {
        speaker = connection;
        if (!zox_has(speaker, ChatTime) || !chat_allowed(world, speaker)) {
            return;
        }
        chat_send_peers(world, e, speaker, zox_getv(speaker, NetPeerId), text);
    } else {
        speaker = net_peer_by_id(world, peers, count, id);
    }
    if (speaker) {
        generate_name((uint) zox_getv(speaker, Seed), name);    // as its body is named (controllers/net)
    }
    const entity player = zox_get_link(world, e, NetLink);
    if (zox_valid(player)) {
        chat_show(world, player, 0, name, text);
    }
}

