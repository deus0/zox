// tst: network_edits_host, no edit goes with a host
//  - as network_edits, a host and two clients in one program. Nobody hears anybody: each hosts, and edits a block. They hear each other again:
//    all three have each one's
//  - the host leaves, and before they know it each client edits a block: the host
//    never hears of those
//  - client 1 hosts then: both have both, and the one the host made before
//  - run: bash bsh/tst.sh network_edits_host
static byte zox_tst_nedits_host_stage = 0;

byte zox_tst_network_edits_host_ready(ecs* world) {
    byte* stage = &zox_tst_nedits_host_stage;
    const int3 apart[] = { { 8, 0, 0 }, { 9, 0, 0 }, { 10, 0, 0 } }, before = { 4, 0, 0 }, own = { 5, 0, 0 }, other = { 6, 0, 0 }, after = { 7, 0, 0 };
    if (*stage == 0) {
        zox_tst_nedits_begun(world, 3);
        *stage = 1;
    } else if (*stage == 1) {
        zox_tst_waiting = "both clients in the room";
        // one after the other: the first has the lower number
        if (!zox_tst_nedits_joined(world, 1) || !zox_tst_nedits_joined(world, 2)) {
            return 0;
        }
        zox_tst_nedits_make(world, 0, before, 1, 7);
        *stage = 2;
    } else if (*stage == 2) {
        zox_tst_waiting = "the host's edit on both";
        if (!zox_tst_nedits_has(world, 1, before, 1, 7) || !zox_tst_nedits_has(world, 2, before, 1, 7)) {
            return 0;
        }
        zox_net_lose_percent = 100;
        *stage = 3;
    } else if (*stage == 3) {
        zox_tst_waiting = "each to host a room";
        byte hosts = 0;
        for (byte i = 1; i < 3; i++) {
            zox_tst_host_silent(world, zox_tst_nedits[i].link);
            hosts += zox_has(zox_tst_nedits[i].link, NetRoom);
        }
        if (hosts < 2) {
            return 0;
        }
        for (byte i = 0; i < 3; i++) {
            zox_tst_nedits_make(world, i, apart[i], 1, 20 + i);
        }
        *stage = 4;
    } else if (*stage == 4) {
        zox_net_lose_percent = 0;       // a frame after: they were each host's own
        zox_tst_waiting = "all in the first host's room again, with what each made";
        for (byte i = 0; i < 9; i++) {
            if (!zox_tst_nedits_has(world, i / 3, apart[i % 3], 1, 20 + i % 3)) {
                return 0;
            }
        }
        zox_tst_check(!zox_has(zox_tst_nedits[1].link, NetRoom) && !zox_has(zox_tst_nedits[2].link, NetRoom), "a client hosts still");
        net_leave(world, zox_get_link(world, zox_tst_nedits[0].link, NetLink));
        zox_tst_nedits_make(world, 1, own, 2, 8);
        zox_tst_nedits_make(world, 2, other, 3, 9);
        *stage = 5;
    } else if (*stage == 5) {
        zox_tst_waiting = "the first client to host, and all of them on both";
        if (!zox_has(zox_tst_nedits[1].link, NetRoom)) {
            return 0;
        }
        for (byte i = 1; i < 3; i++) {
            if (!zox_tst_nedits_has(world, i, before, 1, 7) || !zox_tst_nedits_has(world, i, own, 2, 8) || !zox_tst_nedits_has(world, i, other, 3, 9)) {
                return 0;
            }
        }
        zox_tst_check(!terrain_edits_at(world, zox_tst_nedits[0].terrain, own), "the host that left heard of what came after");
        zox_tst_nedits_make(world, 1, after, 1, 3);
        *stage = 6;
    } else {
        zox_tst_waiting = "the next host's own edit on the other";
        return zox_tst_nedits_has(world, 2, after, 1, 3);
    }
    return 0;
}
