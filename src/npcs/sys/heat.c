// a chunk npcs spawn in has the heat they walk by (ai/navi), one out of their zone lets it go
void npc_zone_heat_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NpcSpawnZone);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NpcSpawnZone, active);
        if (active->value) {
            zox_add_id(e, zox_id(NaviOctree));
        } else {
            zox_remove_id(e, zox_id(NaviOctree));
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_zone_heat_system);
