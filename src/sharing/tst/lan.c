// tst: network_lan_sharing, what's shared is on every machine, one asking late, and only its owner has a say
//  - the host's thing is linked to one it shares later. Client 1 has one of its own, client 2 hears of it by the host
//  - client 2 asks to be told only once they've changed
//  - client 1 takes the host's for its own and sets it: the host's stays as it is. Client 2 sets a copy: that's caught
//  - then both go, and are gone everywhere
//  - client 1 says what can't be read: the host has it no more, and client 2 hears it left
//  - run: bash bsh/tst.sh network_lan_sharing
static entity zox_tst_lan_sharing_player = 0;
static entity zox_tst_lan_sharing_character = 0;
static entity zox_tst_lan_sharing_link = 0;
static entity zox_tst_lan_sharing_kind = 0;
static entity zox_tst_lan_sharing_own = 0;      // the host's thing, or client 1's
static entity zox_tst_lan_sharing_other = 0;    // what the host's is linked to
static byte zox_tst_lan_sharing_stage = 0;

static void zox_tst_lan_sharing_open(ecs* world) {
    if (zox_tst_machine()) {
        share_open(world, net_host_connection(world, zox_tst_lan_sharing_link));
        return;
    }
    entity peers[zox_net_peers_max];
    const uint count = net_peers(world, zox_tst_lan_sharing_link, peers, zox_net_peers_max);
    for (uint i = 0; i < count; i++) {
        share_open(world, peers[i]);
    }
}

static entity zox_tst_lan_sharing_make(ecs* world, int number) {
    const entity e = zox_ins(world, zox_tst_lan_sharing_kind);
    zox_setv(e, ShareTestInt, number);
    share(world, e);
    return e;
}

byte zox_tst_network_lan_sharing_ready(ecs* world) {
    const byte me = zox_tst_machine();
    byte* stage = &zox_tst_lan_sharing_stage;
    if (*stage == 0) {
        zox_tst_lan_sharing_player = zox_new();
        zox_tst_lan_sharing_character = zox_new();
        zox_setv(zox_tst_lan_sharing_character, Position3D, float3_zero);
        zox_setv(zox_tst_lan_sharing_character, Rotation3D, float4_identity);
        zox_tst_lan_sharing_kind = zox_tst_sharing_kind(world);
        zox_add(zox_id(ShareTestInt), SharedAll);   // there is no land here for them to be near in
        *stage = 1;
        return 0;
    }
    if (*stage == 1) {
        zox_tst_lan_sharing_link = zox_tst_room_ready(world, zox_tst_lan_sharing_player, zox_tst_lan_sharing_character);
        if (!zox_tst_lan_sharing_link) {
            return 0;
        }
        if (me != 2) {
            zox_tst_lan_sharing_open(world);
            zox_tst_lan_sharing_own = zox_tst_lan_sharing_make(world, me ? 200 : 100);
        }
        if (!me) {
            zox_tst_lan_sharing_other = zox_ins(world, zox_tst_lan_sharing_kind);
            zox_setv(zox_tst_lan_sharing_other, ShareTestInt, 300);
            zox_link(world, zox_tst_lan_sharing_own, ShareTestLink, zox_tst_lan_sharing_other);
        }
        *stage = 2;
        return 0;
    }
    if (*stage == 2) {
        zox_tst_waiting = "the host and client 1 to have each other's";
        if ((me != 2 && !zox_tst_sharing_find(world, me ? 100 : 200)) || !zox_tst_meet("told")) {
            return 0;
        }
        if (!me) {
            zox_setv(zox_tst_lan_sharing_own, ShareTestInt, 101);
            share(world, zox_tst_lan_sharing_other);
        } else if (me == 1) {
            zox_setv(zox_tst_lan_sharing_own, ShareTestInt, 201);
        } else {
            zox_tst_lan_sharing_open(world);
        }
        *stage = 3;
        return 0;
    }
    const entity first = zox_tst_sharing_find(world, 101), second = zox_tst_sharing_find(world, 201);
    if (*stage == 3) {
        zox_tst_waiting = "all three things as they are now, and the link";
        const entity other = zox_tst_sharing_find(world, 300);
        if (!first || !second || !other || zox_get_link(world, first, ShareTestLink) != other || !zox_tst_meet("changed")) {
            return 0;
        }
        if (me == 1) {
            // as if it ran it itself, then something it does run, to know when the host has had both
            zox_set_link(world, first, OwnerLink, 0);
            zox_setv(first, ShareTestInt, 999);
            zox_add(first, ShareDirty);
            zox_setv(zox_tst_lan_sharing_own, ShareTestPlace, ((float3) { 1, 2, 3 }));
        } else if (me == 2) {
            const int fails = zox_tst_fails;
            zox_setv(first, ShareTestInt, 101);
            const byte caught = zox_tst_fails == fails + 1;
            zox_tst_fails = fails;      // that one was asked for
            zox_tst_check(caught, "a copy was set here and nobody said so");
        }
        *stage = 4;
        return 0;
    }
    if (*stage == 4) {
        zox_tst_waiting = "client 1's place to be had by all";
        const float3 place = second && zox_has(second, ShareTestPlace) ? zox_getv(second, ShareTestPlace) : float3_zero;
        if (place.z != 3 || !zox_tst_meet("claimed")) {
            return 0;
        }
        zox_tst_check(!zox_tst_sharing_find(world, 999) || me == 1, "a client changed the host's thing");
        zox_tst_check(first || me == 1, "the host's thing went by a client's word");
        if (me != 2) {
            zox_delete(zox_tst_lan_sharing_own);
        }
        *stage = 5;
        return 0;
    }
    if (*stage == 5) {
        zox_tst_waiting = "both to be gone";
        if (first || second || !zox_tst_meet("gone")) {
            return 0;
        }
        if (me == 1) {
            share_put(&zox_getv(net_host_connection(world, zox_tst_lan_sharing_link), SharePeer)->out, 99, NULL, 0);
        }
        *stage = 6;
        return 0;
    }
    zox_tst_waiting = "client 1 to be out for what can't be read";
    entity peers[zox_net_peers_max];
    return net_peers(world, zox_tst_lan_sharing_link, peers, zox_net_peers_max) == (me != 1) && zox_tst_meet("dropped");
}

void zox_tst_network_lan_sharing_check(ecs* world) {
    zox_tst_check(zox_tst_sharing_find(world, 300), "what still is went with them");
    entity_array_d* broken = zox_each_collect(world, zox_id(ShareBroken));
    zox_tst_check(!broken->size, "a peer was told what it can't read");
    dispose_entity_array_d(broken);
}
