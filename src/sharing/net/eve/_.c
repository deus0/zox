// a connection with a journal can be shared with. A room's peer has a place, it's told of what's near that. A client's host has none
static void share_connection_added(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_setv(it->entities[i], SharePeer, calloc(1, sizeof(share_peer)));
        if (zox_has(it->entities[i], NetPeer)) {
            zox_setv(it->entities[i], Position3D, zox_getv(it->entities[i], NetPosition));
        }
    }
}

static void share_connection_broken(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        net_drop(world, it->entities[i]);
    }
}

// a host that's gone, and the room goes on here: its things are this machine's now. For who follows another they go with it
static void share_host_gone(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity room = zox_get_parent(world, it->entities[i]);
        if (zox_valid(room) && zox_has(room, NetRoom)) {
            share_take_all(world, it->entities[i]);
        }
    }
}

// a host that gave its room up to another: that one runs what's shared
static void share_room_joined(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity realm = zox_get_parent(world, it->entities[i]);
        if (zox_valid(realm) && zox_has(realm, Realm)) {    // one that joins from a menu is in none yet
            share_drop_all(world);
        }
    }
}

void zox_events_sharingnet(ecs* world) {
    zox_on_add(share_connection_added, [none] networking.NetJournal);
    zox_on_add(share_connection_broken, [none] sharing.ShareBroken);
    zox_on_add(share_host_gone, [none] networking.NetHostGone);
    zox_on_add(share_room_joined, [none] networking.NetJoined, [none] networking.NetPlayer);
}
