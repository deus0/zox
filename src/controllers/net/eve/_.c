// its host is gone and this one hosts the room (networking/fun/takeover.c): all that lives in it is run here now
void net_realm_here_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity realm = zox_get_parent(world, it->entities[i]);
        if (zox_valid(realm) && zox_has(realm, RunElsewhere)) {
            zox_remove(realm, RunElsewhere);
        }
    }
}

void zox_events_controllersnet(ecs* world) {
    zox_on_add(net_realm_here_event, [none] networking.NetRoom);
}
