// tst: network_lan_chat, what a host and two clients say is in everyone's log, by who said it
//  - each says a line with a new line and an escape in it: the others have it without them, by its speaker's name
//  - then client 1 sends twenty at once as client 2, past what chat_say lets it: client 2 gets chat_burst seconds' worth of
//    them at most, by client 1's name
//  - run: bash bsh/tst.sh network_lan_chat
#define zox_tst_lan_chat_flood 20
static entity zox_tst_lan_chat_player = 0;      // whose room or net player it is, a bare entity
static entity zox_tst_lan_chat_character = 0;   // with its log
static entity zox_tst_lan_chat_link = 0;
static byte zox_tst_lan_chat_stage = 0;

// a machine's lines of a text in this one's log, by the name it has here
static int zox_tst_lan_chat_lines(ecs* world, byte machine, const char* text) {
    char name[64], line[chat_name_max + chat_text_max + 3];
    generate_name(1000 + machine, name);
    snprintf(line, sizeof(line), "%.*s: %s", chat_name_max, machine == zox_tst_machine() ? "You" : name, text);
    const ordered_children entries = zox_get_ordered_children(world, zox_get_child_by_id(world, zox_tst_lan_chat_character, zox_id(GameLog)));
    int count = 0;
    for (int i = 0; i < entries.length; i++) {
        char* said = get_zext_text(zox_get(entries.value[i], TextData));
        count += said && !strcmp(said, line);
        free(said);
    }
    return count;
}

// client 1's peer id is by who joined first: a machine's seed says which it is (zox_tst_room_ready)
static byte zox_tst_lan_chat_id(ecs* world, byte machine) {
    entity peers[zox_net_peers_max];
    const uint count = net_peers(world, zox_tst_lan_chat_link, peers, zox_net_peers_max);
    for (uint i = 0; i < count; i++) {
        if (zox_getv(peers[i], Seed) == 1000 + machine) {
            return zox_getv(peers[i], NetPeerId);
        }
    }
    return zox_net_host_peer;
}

// whether all it put in its journals has come to who it's for
static byte zox_tst_lan_chat_sent(ecs* world) {
    byte sent = 1;
    zox_each_child(world, zox_tst_lan_chat_link, zox_id(NetJournal), connection) {
        sent &= !zox_get(connection, NetJournal)->length;
    }
    return sent;
}

byte zox_tst_network_lan_chat_ready(ecs* world) {
    const byte me = zox_tst_machine();
    if (zox_tst_lan_chat_stage == 0) {
        zox_tst_lan_chat_player = zox_new();
        zox_tst_lan_chat_character = zox_new();
        zox_setv(zox_tst_lan_chat_player, ChatTime, 0);
        zox_setv(zox_tst_lan_chat_character, Seed, 1000 + me);
        zox_setv(zox_tst_lan_chat_character, Position3D, float3_zero);
        zox_setv(zox_tst_lan_chat_character, Rotation3D, float4_identity);
        zox_set_link(world, zox_tst_lan_chat_player, CharacterLink, zox_tst_lan_chat_character);
        spawn_game_log(world, zox_tst_lan_chat_character, zox_tst_lan_chat_player);
        zox_tst_lan_chat_stage = 1;
        return 0;
    }
    if (zox_tst_lan_chat_stage == 1) {
        zox_tst_lan_chat_link = zox_tst_room_ready(world, zox_tst_lan_chat_player, zox_tst_lan_chat_character);
        if (!zox_tst_lan_chat_link) {
            return 0;
        }
        char text[32];
        snprintf(text, sizeof(text), "hi\n from \x1b%i", me);
        zox_tst_check(chat_say(world, zox_tst_lan_chat_player, text), "its first line wasn't let through");
        zox_tst_lan_chat_stage = 2;
        return 0;
    }
    if (zox_tst_lan_chat_stage == 2) {
        zox_tst_waiting = "what everyone said";
        for (byte i = 0; i <= zox_tst_clients(); i++) {
            char text[32];
            snprintf(text, sizeof(text), "hi from %i", i);
            if (zox_tst_lan_chat_lines(world, i, text) != 1) {
                return 0;
            }
        }
        if (!zox_tst_meet("heard")) {
            return 0;
        }
        if (me == 1) {
            const entity host = net_host_connection(world, zox_tst_lan_chat_link);
            const byte other = zox_tst_lan_chat_id(world, 2);
            for (int i = 0; i < zox_tst_lan_chat_flood; i++) {
                chat_send(world, host, other, "flood");
            }
        }
        zox_tst_lan_chat_stage = 3;
        return 0;
    }
    // out of the journal is received: client 1's by the host, then the host's by client 2
    const byte sent = zox_tst_lan_chat_sent(world);
    if (zox_tst_lan_chat_stage == 3) {
        zox_tst_waiting = "the flood to reach the host";
        if (!(me != 1 || sent) || !zox_tst_meet("flooded")) {
            return 0;
        }
        zox_tst_lan_chat_stage = 4;
        return 0;
    }
    zox_tst_waiting = "what the host let through to reach client 2";
    return (me == 1 || zox_tst_lan_chat_lines(world, 1, "flood")) && (me || sent) && zox_tst_meet("relayed");
}

void zox_tst_network_lan_chat_check(ecs* world) {
    const byte me = zox_tst_machine();
    zox_tst_check(!zox_tst_lan_chat_lines(world, 2, "flood"), "client 1 spoke as client 2");
    if (me != 1) {
        const int count = zox_tst_lan_chat_lines(world, 1, "flood");
        zox_tst_check(count >= 1 && count <= chat_burst, "it has [%i] lines of a flood of [%i], expected 1 to [%i]", count,
            zox_tst_lan_chat_flood, (int) chat_burst);
    }
}
