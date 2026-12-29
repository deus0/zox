// once as a realm's kinds are made: on for that frame alone (eve/_.c)
void npc_kinds_share_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_disable(it->system);
    npc_kinds_share(world);
    zox_sys_on_end();
} zoxd_system(npc_kinds_share_system);
