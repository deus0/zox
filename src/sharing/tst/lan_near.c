// tst: network_lan_near, a player walks away from what the host shares and comes back
//  - the host has a bare land of 12 columns and a thing in the first, and one that's for all. Both clients begin there and have both
//  - client 1 walks to the last column: the thing is gone there alone, what's for all isn't. The host changes the thing meanwhile
//  - client 1 walks back: it's there again as it is now, once
//  - run: bash bsh/tst.sh network_lan_near
static entity zox_tst_lan_near_thing = 0;
static entity zox_tst_lan_near_chunks[12];
static entity zox_tst_lan_near_land = 0;
static byte zox_tst_lan_near_stage = 0;

static byte zox_tst_lan_near_count(ecs* world, int number) {
    byte count = 0;
    iter it = zox_each(world, SharedRoot);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_has(it.entities[i], ShareTestInt) && zox_getv(it.entities[i], ShareTestInt) == number;
        }
    }
    return count;
}

byte zox_tst_network_lan_near_ready(ecs* world) {
    const byte me = zox_tst_machine();
    byte* stage = &zox_tst_lan_near_stage;
    if (*stage == 0) {
        zox_tst_lan_sharing_player = zox_new();
        zox_tst_lan_sharing_character = zox_new();
        zox_setv(zox_tst_lan_sharing_character, Position3D, zox_tst_sharing_column(0));
        zox_setv(zox_tst_lan_sharing_character, Rotation3D, float4_identity);
        zox_tst_lan_sharing_kind = zox_tst_sharing_kind(world);
        zox_add(zox_id(ShareTestAll), Shared);
        zox_add(zox_id(ShareTestAll), SharedAll);
        *stage = 1;
        return 0;
    }
    if (*stage == 1) {
        zox_tst_lan_sharing_link = zox_tst_room_ready(world, zox_tst_lan_sharing_player, zox_tst_lan_sharing_character);
        if (!zox_tst_lan_sharing_link) {
            return 0;
        }
        if (!me) {
            zox_tst_lan_near_land = zox_tst_sharing_land(world, zox_tst_lan_near_chunks, 12);
            zox_tst_lan_near_thing = zox_tst_lan_sharing_make(world, 100);
            zox_tst_sharing_put(world, zox_tst_lan_near_thing, zox_tst_lan_near_chunks[0]);
            zox_add(zox_tst_lan_sharing_make(world, 300), ShareTestAll);
        }
        zox_tst_lan_sharing_open(world);
        *stage = 2;
        return 0;
    }
    if (!me) {      // as a game's host does for each peer in its realm (controllers/net)
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, zox_tst_lan_sharing_link, peers, zox_net_peers_max);
        for (uint i = 0; i < count; i++) {
            if (zox_getv(peers[i], NetTick)) {
                zox_set_link(world, peers[i], TerrainLink, zox_tst_lan_near_land);
            }
        }
    }
    if (*stage == 2) {
        zox_tst_waiting = "both things on every machine";
        if (zox_tst_lan_near_count(world, 100) != 1 || zox_tst_lan_near_count(world, 300) != 1 || !zox_tst_meet("near")) {
            return 0;
        }
        if (me == 1) {
            zox_setv(zox_tst_lan_sharing_character, Position3D, zox_tst_sharing_column(11));
        }
        *stage = 3;
        return 0;
    }
    if (*stage == 3) {
        zox_tst_waiting = "client 1 to have it no more, the others still";
        if (zox_tst_lan_near_count(world, 100) != (me != 1) || !zox_tst_meet("far")) {
            return 0;
        }
        zox_tst_check(zox_tst_lan_near_count(world, 300) == 1, "what's for all isn't there");
        if (!me) {
            zox_setv(zox_tst_lan_near_thing, ShareTestInt, 101);
        }
        *stage = 4;
        return 0;
    }
    if (*stage == 4) {
        zox_tst_waiting = "the thing changed where it's near";
        if (zox_tst_lan_near_count(world, 101) != (me != 1) || !zox_tst_meet("changed")) {
            return 0;
        }
        zox_tst_check(me != 1 || (!zox_tst_lan_near_count(world, 100) && !zox_tst_lan_near_count(world, 101)), "client 1 was told of it, far off");
        if (me == 1) {
            zox_setv(zox_tst_lan_sharing_character, Position3D, zox_tst_sharing_column(2));
        }
        *stage = 5;
        return 0;
    }
    zox_tst_waiting = "client 1 to have it again as it is";
    return zox_tst_lan_near_count(world, 101) == 1 && zox_tst_meet("back");
}

void zox_tst_network_lan_near_check(ecs* world) {
    zox_tst_check(!zox_tst_lan_near_count(world, 100) && zox_tst_lan_near_count(world, 101) == 1 && zox_tst_lan_near_count(world, 300) == 1,
        "it has [%i] as it was, [%i] as it is and [%i] of what's for all", zox_tst_lan_near_count(world, 100),
        zox_tst_lan_near_count(world, 101), zox_tst_lan_near_count(world, 300));
}
