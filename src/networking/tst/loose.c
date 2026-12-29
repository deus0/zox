// tst: network_loose, a loose packet comes once or never, and says where its journal was
//  - a room and a net player, each the other's connection. The player says something in its journal, then puts in two loose packets
//  - all that's sent is lost as the second goes: the first has come alone, and after the losing stops the second still doesn't
//  - the journal goes on all the while: what's said last comes, so the second had its time to
//  - run: bash bsh/tst.sh network_loose
static byte zox_tst_loose_stage = 0;
static entity zox_tst_loose_room = 0, zox_tst_loose_player = 0, zox_tst_loose_peer = 0, zox_tst_loose_host = 0;
static int zox_tst_loose_came[2] = { 0 };
static int zox_tst_loose_wrong = 0;
static int zox_tst_loose_said = 0;
static uint zox_tst_loose_ends = 0;     // where the first thing said ends

static void zox_tst_loose_put(ecs* world, byte number) {
    byte data[1000];
    memset(data, number, sizeof(data));
    net_put_loose(zox_getm(zox_tst_loose_host, NetLoose), zox_get(zox_tst_loose_host, NetJournal), zox_get(zox_tst_loose_host, NetJournalSent),
        data, sizeof(data));
}

static void zox_tst_loose_read(ecs* world) {
    uint place;
    byte kind;
    PacketReader r;
    for (int at = 0; net_next_loose(zox_get(zox_tst_loose_peer, NetLooseHeard), &at, &place, &r); ) {
        const byte number = r.data[0];
        zox_tst_loose_wrong += number > 1 || r.size != 1000 || r.data[999] != number || place != 3 + 2 + 4;
        zox_tst_loose_came[number > 0]++;
    }
    for (int at = 0; net_next_entry(zox_get(zox_tst_loose_peer, NetEntries), zox_get(zox_tst_loose_peer, NetJournalHeard), &at, &kind, &r); ) {
        zox_tst_loose_said++;
        if (zox_tst_loose_said == 1) {
            zox_tst_loose_ends = net_entry_place(zox_get(zox_tst_loose_peer, NetEntries), zox_get(zox_tst_loose_peer, NetJournalHeard), at);
        }
    }
}

byte zox_tst_network_loose_ready(ecs* world) {
    byte* stage = &zox_tst_loose_stage;
    if (*stage < 3) {
        if (!zox_tst_network_spawn_ready(world, stage, &zox_tst_loose_room, &zox_tst_loose_player, 1)) {
            return 0;
        }
        zox_tst_loose_peer = spawn_net_peer(world, zox_tst_loose_room, 1, 0, zox_tst_network_loopback,
            zox_tst_network_port(world, zox_tst_loose_player));
        zox_tst_loose_host = net_host_connection(world, zox_tst_loose_player);
        net_say(world, zox_tst_loose_host, 1, 200, "one", 4);
        zox_tst_loose_put(world, 0);
        *stage = 3;
        return 0;
    }
    zox_setv(zox_tst_loose_peer, NetLastSeen, zox_net_clock());
    zox_tst_loose_read(world);
    if (*stage == 3) {
        zox_tst_waiting = "the first to come, and what was said";
        if (!zox_tst_loose_came[0] || !zox_tst_loose_said || zox_get(zox_tst_loose_host, NetJournal)->length) {
            return 0;
        }
        zox_net_lose_percent = 100;
        zox_tst_loose_put(world, 1);
        *stage = 4;
        return 0;
    }
    if (*stage == 4) {
        zox_tst_waiting = "the second to have gone";
        if (zox_get(zox_tst_loose_host, NetLoose)->length) {
            return 0;
        }
        zox_net_lose_percent = 0;
        net_say(world, zox_tst_loose_host, 1, 200, "two", 4);
        *stage = 5;
        return 0;
    }
    zox_tst_waiting = "what's said last";
    return zox_tst_loose_said == 2;
}

void zox_tst_network_loose_check(ecs* world) {
    (void) world;
    zox_net_lose_percent = 0;
    zox_tst_check(zox_tst_loose_came[0] == 1 && !zox_tst_loose_came[1], "the first came [%i] times and the lost one [%i], expected 1 and 0",
        zox_tst_loose_came[0], zox_tst_loose_came[1]);
    zox_tst_check(!zox_tst_loose_wrong, "[%i] came other than they went, or from another place in the journal", zox_tst_loose_wrong);
    zox_tst_check(zox_tst_loose_ends == 3 + 2 + 4, "what was said ends at [%u] of all that came, expected 9", zox_tst_loose_ends);
}
