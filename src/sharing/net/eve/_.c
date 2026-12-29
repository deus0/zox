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

void zox_events_sharingnet(ecs* world) {
    zox_on_add(share_connection_added, [none] networking.NetJournal);
    zox_on_add(share_connection_broken, [none] sharing.ShareBroken);
}
