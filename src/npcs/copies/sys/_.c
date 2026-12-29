#include "kinds.c"
#include "hide.c"

void zox_systems_npccopies(ecs* world) {
    zox_system(
        npc_copy_hide_system,
        zoxp_update,
        [none] npcs.NpcMade,
        [none] (sharing.OwnerLink, *),
        [none] !core.Dead
    );
    zox_system_immediate(
        npc_kinds_share_system,
        zoxp_writable,
        0
    );
    zox_disable(zox_id(npc_kinds_share_system));
}
