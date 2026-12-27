#include "raycaster.c"

void zox_prefabs_vrays(ecs* world) {
    prefab_raycaster = spawn_prefab_raycaster(world);
    zox_add(prefab_character3_player, GizmoOwner);
}
