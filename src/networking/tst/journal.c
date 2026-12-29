// tst: network_journal, a thousand numbered entries come once each and in order, a third of all packets lost, answers too
//  - a room and a net player, each the other's connection. The player puts them all in at once, one of them too big for a packet
//  - the room says one thing back the other way at the same time
//  - run: bash bsh/tst.sh network_journal
#define zox_tst_journal_count 1000
#define zox_tst_journal_big 5000    // the size of the middle one
static byte zox_tst_journal_stage = 0;
static entity zox_tst_journal_room = 0, zox_tst_journal_player = 0;
static entity zox_tst_journal_peer = 0, zox_tst_journal_host = 0;   // the player's connection in the room, and the room's in the player
static int zox_tst_journal_next = 0;        // the number that's due
static int zox_tst_journal_wrong = 0;       // how many came that weren't, or not whole
static int zox_tst_journal_back = 0;

static void zox_tst_journal_read(ecs* world) {
    const NetEntries* entries = zox_get(zox_tst_journal_peer, NetEntries);
    const NetJournalHeard* heard = zox_get(zox_tst_journal_peer, NetJournalHeard);
    byte kind;
    PacketReader r;
    for (int at = 0; net_next_entry(entries, heard, &at, &kind, &r); zox_tst_journal_next++) {
        const byte by = packet_read_byte(&r), type = packet_read_byte(&r);
        const uint number = packet_read_uint(&r);
        const int size = number == zox_tst_journal_count / 2 ? zox_tst_journal_big : 4 + (int) number % 30;
        zox_tst_journal_wrong += kind != zox_net_entry_said || by != 1 || type != 200 || !r.ok ||
            number != (uint) zox_tst_journal_next || r.size != 2 + size || r.data[r.size - 1] != (size > 4 ? 7 : r.data[5]);
    }
    int at = 0;
    while (net_next_entry(zox_get(zox_tst_journal_host, NetEntries), zox_get(zox_tst_journal_host, NetJournalHeard), &at, &kind, &r)) {
        zox_tst_journal_back++;
    }
}

byte zox_tst_network_journal_ready(ecs* world) {
    if (zox_tst_journal_stage < 3) {
        if (!zox_tst_network_spawn_ready(world, &zox_tst_journal_stage, &zox_tst_journal_room, &zox_tst_journal_player, 1)) {
            return 0;
        }
        zox_tst_journal_peer = spawn_net_peer(world, zox_tst_journal_room, 1, 0, zox_tst_network_loopback,
            zox_tst_network_port(world, zox_tst_journal_player));
        zox_tst_journal_host = net_host_connection(world, zox_tst_journal_player);
        zox_net_lose_percent = 33;
        byte data[zox_tst_journal_big];
        memset(data, 7, sizeof(data));
        for (uint i = 0; i < zox_tst_journal_count; i++) {
            memcpy(data, (byte[4]) { i & 0xff, i >> 8, 0, 0 }, 4);
            net_say(world, zox_tst_journal_host, 1, 200, data, i == zox_tst_journal_count / 2 ? zox_tst_journal_big : 4 + (int) i % 30);
        }
        net_say(world, zox_tst_journal_peer, 0, 200, data, 4);
        zox_tst_journal_stage = 3;
        return 0;
    }
    zox_setv(zox_tst_journal_peer, NetLastSeen, zox_net_clock());   // it sends nothing else, the room would let it go
    zox_tst_journal_read(world);
    if (zox_tst_journal_wrong) {
        return 1;
    }
    zox_tst_waiting = "every entry to have come, and to be known to";
    return !zox_get(zox_tst_journal_host, NetJournal)->length && !zox_get(zox_tst_journal_peer, NetJournal)->length &&
        zox_tst_journal_next >= zox_tst_journal_count && zox_tst_journal_back;
}

void zox_tst_network_journal_check(ecs* world) {
    (void) world;
    zox_net_lose_percent = 0;
    zox_tst_check(zox_tst_journal_next == zox_tst_journal_count, "[%i] of [%i] entries came", zox_tst_journal_next, zox_tst_journal_count);
    zox_tst_check(!zox_tst_journal_wrong, "[%i] came out of order or not whole", zox_tst_journal_wrong);
    // a race is luck, so by where they run: a worker reads what another put in the room, only a barrier has it done by then
    zox_tst_check(zox_has_id(zox_id(packet_recieve_system), zoxp_update) && !zox_has_id(zox_id(net_journal_receive_system), zoxp_update),
        "a room's segments are read as they're still put in it");
    zox_tst_check(zox_tst_journal_back == 1, "[%i] came the other way, expected one", zox_tst_journal_back);
}
