// a copy is drawn as near as an npc is. Whether it's here at all its owner says
void npc_copy_hide_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity chunk = zox_get_link(world, e, ChunkLink);
        if (zox_valid(chunk)) {
            npc_hide_far(world, e, chunk);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_copy_hide_system);
