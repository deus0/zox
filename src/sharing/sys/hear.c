// what came from each peer, made and changed here. Collected first: a broken one's connection may go
void share_hear_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_disable(it->system);
    share_watch(world);
    entity_array_d* hearing = zox_each_collect(world, zox_id(ShareHearing));
    for (size_t i = 0; i < hearing->size; i++) {
        const entity e = hearing->data[i];
        zox_remove(e, ShareHearing);
        share_hear(world, e);
    }
    dispose_entity_array_d(hearing);
    zox_sys_on_end();
} zoxd_system(share_hear_system);
