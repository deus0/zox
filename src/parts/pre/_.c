#include "attach_slot.c"
#include "body_slot.c"

void spawn_prefabs_bodys(ecs* world) {
    if (prefab_character3) {
        zox_prefab_character_add(BodySize);
        zox_prefab_character_add(BodyDirty);
    }
    // Body is after Characters: on a player's too, a prefab made already has no child its own gets later
    if (prefab_character3_skeleton) {
        zox_add(spawn_body_slot(world, prefab_character3_skeleton, body_anchor_core, zox_slot_core), Body);
        zox_add(spawn_body_slot(world, prefab_character3_player, body_anchor_core, zox_slot_core), Body);
    }
}
