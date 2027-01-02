// the near chunks loaded of a load ui's realm (RealmLink), x of y; none till it has a terrain, spawned after the ui
//  - query: the terrains, their StreamLoaded counted by stream_end_system
static uint2 load_ui_chunks(ecs* world, query* query, entity realm) {
    uint2 chunks = { 0, 0 };
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(StreamLoaded);
        for (int j = 0; j < it2.count; j++) {
            if (realm && zox_get_parent(world, it2.entities[j]) == realm) {
                zox_sys_i_2(StreamLoaded, loaded);
                chunks = (uint2) { loaded->value, stream_near_chunks(realm_world_height(world, realm)) };
            }
        }
    }
    return chunks;
}

// the load ui's second line: the near chunks loaded of those it waits for, Chunks [3/204]
void load_ui_chunks_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const uint2 chunks = load_ui_chunks(world, query, zox_get_link(world, e, RealmLink));
        char text[32];
        snprintf(text, sizeof(text), "Chunks [%u/%u]", chunks.x, chunks.y);
        set_entity_text(world, e, text);
    }
    zox_sys_on_end();
} zoxd_system(load_ui_chunks_system);

void load_ui_bar_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BarLevel);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(BarLevel, level);
        const uint2 chunks = load_ui_chunks(world, query, zox_get_link(world, e, RealmLink));
        level->value = chunks.y ? float_min(1, (float) chunks.x / chunks.y) : 0;
    }
    zox_sys_on_end();
} zoxd_system(load_ui_bar_system);
