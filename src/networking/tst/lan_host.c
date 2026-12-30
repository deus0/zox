// tst: network_lan_host_left, network_lan_host_killed: a room of three goes on when its host is gone
//  - peer 1 hosts it then, peer 2 has it as its host, and they see each other move. It's the same room, its next number
//  - left: the host says so as it goes. It finds the room at its new host, and joins as anyone does
//  - killed: its program ends with no word. 15 seconds of silence are put back in time, not waited for
//  - run: bash bsh/tst.sh network_lan_host_left
static byte zox_tst_lan_host_stage = 0;
static byte zox_tst_lan_host_me = 0;        // its id in the first room
static uint zox_tst_lan_host_room = 0;

// its player's room or net player as it is now
static entity zox_tst_lan_host_link(ecs* world) {
    const entity link = !zox_tst_lan_player ? 0 : zox_get_link(world, zox_tst_lan_player, NetLink);
    return zox_valid(link) ? link : 0;
}

// it moves to where one of this id is at this step, and whether it sees a peer of an id where another of the first room is
static void zox_tst_lan_host_move(ecs* world, byte step) {
    zox_setv(zox_tst_lan_character, Position3D, zox_tst_lan_place(zox_tst_lan_host_me + 10 * step));
}

static byte zox_tst_lan_host_sees(ecs* world, byte id, byte who, byte step) {
    const entity link = zox_tst_lan_host_link(world);
    const entity peer = link ? zox_tst_netpeers_peer(world, link, id) : 0;
    return peer && float3_distance(zox_getv(peer, NetPosition), zox_tst_lan_place(who + 10 * step)) < 0.01f;
}

// peer 1 hosts with peer 2 in its room
static byte zox_tst_lan_host_taken(ecs* world, byte step) {
    const entity link = zox_tst_lan_host_link(world);
    return link && (zox_tst_lan_host_me == 1 ?
        zox_has(link, NetRoom) && zox_tst_lan_host_sees(world, 2, 2, step) :
        zox_has(link, NetJoined) && zox_tst_lan_host_sees(world, zox_net_host_peer, 1, step));
}

static byte zox_tst_lan_host_begun(ecs* world) {
    if (!zox_tst_lan_joined(world)) {
        return 0;
    }
    zox_tst_lan_host_me = zox_tst_lan_id(world);
    zox_tst_lan_host_room = zox_getv(zox_tst_lan_link, NetRoomId);
    return 1;
}

static byte zox_tst_lan_host_gone(ecs* world, byte killed) {
    const byte me = zox_tst_lan_host_me;
    byte* stage = &zox_tst_lan_host_stage;
    if (*stage == 0) {
        if (zox_tst_lan_host_begun(world) && zox_tst_meet("begun")) {
            *stage = 1;
        }
        return 0;
    }
    if (*stage == 1) {
        if (!me && killed) {
            zox_tst_host_killed();
        } else if (!me) {
            net_leave(world, zox_tst_lan_player);
            *stage = 2;
            return 0;
        }
        zox_tst_waiting = "peer 1 to host, and to see each other there";
        zox_tst_lan_host_move(world, 1);
        if (killed) {
            zox_tst_host_silent(world, zox_tst_lan_host_link(world));
        }
        zox_tst_check(me != 2 || !zox_has(zox_tst_lan_host_link(world), NetRoom), "peer 2 hosts too, it's peer 1's to");
        if (!zox_tst_lan_host_taken(world, 1)) {
            return 0;
        }
        *stage = 2;
    }
    if (*stage == 2) {
        zox_tst_waiting = "all to be there";
        if (!zox_tst_meet_from("taken", killed)) {
            return 0;
        }
        *stage = killed ? 4 : 3;
        return 0;
    }
    if (*stage == 3) {
        zox_tst_waiting = "the first host back, in the room of the next";
        zox_tst_lan_host_move(world, 2);
        const entity link = me ? zox_tst_lan_host_link(world) : net_browse(world, zox_tst_lan_player);
        if (!me && !zox_has(link, NetJoined)) {
            zox_set_link(world, link, NetTransformLink, zox_tst_lan_character);
            const NetRoomsFound* found = zox_get(link, NetRoomsFound);
            if (found->length) {
                net_join_room(world, link, found->value[0], 3000);
            }
            return 0;
        }
        const byte sees = me == 1 ? zox_tst_lan_host_sees(world, 2, 2, 2) && zox_tst_lan_host_sees(world, 3, 0, 2) :
            zox_tst_lan_host_sees(world, zox_net_host_peer, 1, 2) && zox_tst_lan_host_sees(world, me ? 3 : 2, me ? 0 : 2, 2);
        if (!sees || !zox_tst_meet("back")) {
            return 0;
        }
        *stage = 4;
    }
    return *stage == 4;
}

byte zox_tst_network_lan_host_left_ready(ecs* world) {
    return zox_tst_lan_host_gone(world, 0);
}

byte zox_tst_network_lan_host_killed_ready(ecs* world) {
    return zox_tst_lan_host_gone(world, 1);
}

void zox_tst_network_lan_host_check(ecs* world) {
    const entity link = zox_tst_lan_host_link(world);
    zox_tst_check(link && zox_getv(link, NetRoomId) == zox_tst_lan_host_room && zox_getv(link, NetRoomTurn) == net_turn_next(0, 1),
        "it's another room, or not its next host's: [%u]", link ? zox_getv(link, NetRoomTurn) : 0);
    const byte news = zox_has(zox_tst_lan_player, NetNews) ? zox_getv(zox_tst_lan_player, NetNews) : 0;
    const byte expected = !zox_tst_lan_host_me ? 0 : zox_tst_lan_host_me == 1 ? net_news_hosts : net_news_other_host;
    zox_tst_check(news == expected, "its player was told [%i], expected [%i]", news, expected);
}

// tst: network_lan_host_unready, who has nothing to host yet is passed over
//  - peer 1 is next and isn't ready (NetNotReady) as the host leaves: peer 2 hosts, and peer 1 goes on with it
//  - run: bash bsh/tst.sh network_lan_host_unready
byte zox_tst_network_lan_host_unready_ready(ecs* world) {
    const byte me = zox_tst_lan_host_me;
    byte* stage = &zox_tst_lan_host_stage;
    if (*stage == 0) {
        if (zox_tst_lan_host_begun(world)) {
            if (zox_tst_lan_host_me == 1) {
                zox_add(zox_tst_lan_link, NetNotReady);
            }
            *stage = zox_tst_meet("begun");
        }
        return 0;
    }
    if (!me) {
        if (*stage == 1) {
            net_leave(world, zox_tst_lan_player);
            *stage = 2;
        }
        return zox_tst_meet("taken");
    }
    zox_tst_waiting = "peer 2 to host, and to see each other there";
    zox_tst_lan_host_move(world, 1);
    const entity link = zox_tst_lan_host_link(world);
    zox_tst_check(me != 1 || (link && !zox_has(link, NetRoom)), "peer 1 hosts, with nothing to");
    return link && (me == 2 ? zox_has(link, NetRoom) && zox_tst_lan_host_sees(world, 1, 1, 1) :
        zox_has(link, NetJoined) && zox_tst_lan_host_sees(world, zox_net_host_peer, 2, 1)) && zox_tst_meet("taken");
}

// tst: network_lan_host_split, two hosts of one room end as one
//  - all three hear nobody: the room is three, each with a host of its own. They hear each other again: all are in the first host's
//  - then nobody hears the host alone: peer 1 hosts with peer 2, and once the host is heard they are in its room again
//  - run: bash bsh/tst.sh network_lan_host_split
// all three in the room of the first, each seen where it is
static byte zox_tst_lan_host_all(ecs* world, byte step) {
    const byte me = zox_tst_lan_host_me, other = me == 1 ? 2 : 1;
    const entity link = zox_tst_lan_host_link(world);
    return link && zox_has(link, NetRoom) == !me && zox_tst_lan_host_sees(world, other, other, step) &&
        zox_tst_lan_host_sees(world, me ? zox_net_host_peer : 2, me ? 0 : 2, step);
}

byte zox_tst_network_lan_host_split_ready(ecs* world) {
    const byte me = zox_tst_lan_host_me;
    const entity link = zox_tst_lan_host_link(world);
    byte* stage = &zox_tst_lan_host_stage;
    if (*stage == 0) {
        if (zox_tst_lan_host_begun(world) && zox_tst_meet("begun")) {
            zox_net_lose_percent = 100;
            *stage = 1;
        }
        return 0;
    }
    if (*stage == 1) {
        zox_tst_waiting = "each to host a room";
        zox_tst_host_silent(world, zox_tst_lan_host_link(world));
        if (!link || !zox_has(link, NetRoom) || !zox_tst_meet("apart")) {
            return 0;
        }
        zox_tst_lan_host_move(world, 1);
        zox_net_lose_percent = 0;
        *stage = 2;
        return 0;
    }
    if (*stage == 2) {
        zox_tst_waiting = "all in the first host's room again";
        if (!zox_tst_lan_host_all(world, 1) || !zox_tst_meet("joined_again")) {
            return 0;
        }
        zox_net_lose_percent = me ? 0 : 100;
        *stage = 3;
        return 0;
    }
    if (*stage == 3) {
        zox_tst_waiting = "peer 1 to host peer 2";
        zox_tst_lan_host_move(world, 2);
        zox_tst_host_silent(world, link);
        if ((me && !zox_tst_lan_host_taken(world, 2)) || !zox_tst_meet("apart_again")) {
            return 0;
        }
        zox_net_lose_percent = 0;
        *stage = 4;
        return 0;
    }
    zox_tst_waiting = "both in the first host's room again";
    return zox_tst_lan_host_all(world, 2) && zox_tst_meet("ended");
}

void zox_tst_network_lan_host_split_check(ecs* world) {
    const entity link = zox_tst_lan_host_link(world);
    zox_tst_check(zox_tst_lan_host_stage == 4 && link && !zox_getv(link, NetRoomTurn), "it got to step [%i] of 4, with host [%u]",
        zox_tst_lan_host_stage, link ? zox_getv(link, NetRoomTurn) : 0);
}

static void zox_tsts_lan_host() {
    zox_tst_add_machines("network_lan_host_left", zox_tst_network_lan_host_left_ready, zox_tst_network_lan_host_check, 20);
    zox_tst_add_machines("network_lan_host_killed", zox_tst_network_lan_host_killed_ready, zox_tst_network_lan_host_check, 20);
    zox_tst_add_machines("network_lan_host_unready", zox_tst_network_lan_host_unready_ready, NULL, 20);
    zox_tst_add_machines("network_lan_host_split", zox_tst_network_lan_host_split_ready, zox_tst_network_lan_host_split_check, 40);
}
