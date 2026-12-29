// Several programs in one test, each on a machine of its own on one lan (bsh/tests/machines.sh): a host and its clients
//  - zox_tst_add_machines(name, ready, check, seconds) adds it, the same two functions for every program, and a row of it in
//    bsh/tests/machines.sh says how many clients it has. zox_tst_machine() says which one this is
//  - zox_tst_room_ready gets them all into the host's room, found and joined as a player does
//  - zox_tst_meet("step") is 1 once every program got there: they wait for each other by it, not by seconds, and not by the
//    network that's being tested
//  - bash bsh/tst.sh <name> runs them all, a log each

// 0 the host, 1 and up its clients
byte zox_tst_machine() {
    const char* machine = getenv("zox_tst_machine");
    return machine ? (byte) atoi(machine) : 0;
}

uint zox_tst_clients() {
    const char* clients = getenv("zox_tst_clients");
    return clients ? (uint) atoi(clients) : 0;
}

// a file for each program that got here, in a folder the runner empties before they start
//  - first: from which of them on it's waited for, 1 once the host is gone
byte zox_tst_meet_from(const char* step, uint first) {
    const char* folder = getenv("zox_tst_meet");
    char path[1024];
    if (!folder) {
        return 0;
    }
    snprintf(path, sizeof(path), "%s/%s_%i", folder, step, zox_tst_machine());
    FILE* file = fopen(path, "ab");
    if (file) {
        fclose(file);
    }
    for (uint i = first; i <= zox_tst_clients(); i++) {
        snprintf(path, sizeof(path), "%s/%s_%u", folder, step, i);
        if (access(path, F_OK) != 0) {
            return 0;
        }
    }
    return 1;
}

byte zox_tst_meet(const char* step) {
    return zox_tst_meet_from(step, 0);
}

// the host's room, or a client's net player in it, once everyone is there and has heard of everyone, 0 till then
//  - player: whose it is, a bare entity will do; streamed: its character, a bare entity with a place
entity zox_tst_room_ready(ecs* world, entity player, entity streamed) {
    entity link = zox_get_link(world, player, NetLink);
    if (!zox_valid(link)) {
        zox_tst_waiting = "a room or a socket to open";
        zox_tst_network_begin();
        link = zox_tst_machine() ? net_browse(world, player) : net_host(world, player, "Lan");
        if (link) {
            zox_set_link(world, link, NetTransformLink, streamed);
        }
        return 0;
    }
    if (zox_tst_machine() && !zox_has(link, NetJoined)) {
        const NetRoomsFound* found = zox_get(link, NetRoomsFound);
        zox_tst_waiting = found->length ? "the host's welcome" : "the host's room to be found";
        if (found->length) {
            net_join_room(world, link, found->value[0], 1000 + zox_tst_machine());    // once: not again while it's asking
        }
        return 0;
    }
    zox_tst_waiting = "everyone else in the room";
    entity peers[zox_net_peers_max];
    return net_peers(world, link, peers, zox_net_peers_max) == zox_tst_clients() && zox_tst_meet("joined") ? link : 0;
}

// a test of several programs, the host's by its name, each client's <name>_client. Manual till it's proved
void zox_tst_add_machines_from(const char* file, const char* name, const char* client, byte (*ready)(ecs* world),
    void (*check)(ecs* world), double seconds)
{
    const char* names[2] = { name, client };
    for (byte i = 0; i < 2; i++) {
        zox_tst_add_from(file, names[i], ready, check, seconds);
        zox_tst_set_setup(names[i], NULL, 1);
        zox_tst_set_manual(names[i]);
    }
}
#define zox_tst_add_machines(name, ready, check, seconds)\
    zox_tst_add_machines_from(__FILE__, name, name "_client", ready, check, seconds)

// a client's first host hasn't been heard for as long as it takes: that's put back in time, not waited for
void zox_tst_host_silent(ecs* world, entity link) {
    const entity host = zox_valid(link) && zox_has(link, NetJoined) && !zox_getv(link, NetRoomTurn) ? net_host_connection(world, link) : 0;
    if (zox_valid(host) && !zox_has(link, NetHostLost)) {
        zox_setv(host, NetLastSeen, zox_net_clock() - zox_net_peer_timeout - 1);
    }
}

// this program ends as it stands, saying nothing to the others: its row in machines.sh has "killed"
void zox_tst_host_killed() {
    zox_tst_meet("killed");
#ifndef zox_windows
    kill(getpid(), SIGKILL);
#else
    _exit(137);
#endif
}
