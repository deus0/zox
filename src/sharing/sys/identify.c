// gives IDs to what's shared, from its first peer on: spawners and observers can't, they're deferred
void share_identify_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_disable(it->system);    // first: one asking as these get theirs has it on again
    share_watch(world);
    entity_array_d* identify = zox_each_collect(world, zox_id(ShareIdentify));
    entity_array_d* definitions = zox_each_collect(world, zox_id(Shared));
    for (size_t i = 0; i < identify->size; i++) {
        const entity e = identify->data[i];
        share_identify(world, definitions, e);
        zox_remove(e, ShareIdentify);
    }
    dispose_entity_array_d(definitions);
    dispose_entity_array_d(identify);
    zox_sys_on_end();
} zoxd_system(share_identify_system);
