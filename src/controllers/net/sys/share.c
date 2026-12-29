// what's shared is told once there's land here to put it in: a client asks its host, a host each of its peers
void net_share_open_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity room = zox_get_parent(world, e);
        const entity realm = zox_valid(room) ? zox_get_parent(world, room) : 0;
        const entity terrain = zox_valid(realm) && zox_has(realm, Realm) ? zox_get_link(world, realm, TerrainLink) : 0;
        if (zox_valid(terrain) && !zox_has(terrain, Loading)) {
            share_open(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_share_open_system);

// what lives in a joined room's realm is run by its host: none of it is made here (npcs/sys/can_spawn.c)
void net_realm_elsewhere_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity realm = zox_get_parent(world, it->entities[i]);
        if (zox_valid(realm) && zox_has(realm, Realm) && !zox_has(realm, RunElsewhere)) {
            zox_add(realm, RunElsewhere);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_realm_elsewhere_system);
