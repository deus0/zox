#include "menu.c"

entity prefab_menu_crafting;

void spawn_prefabs_crafting(ecs* world) {
    prefab_menu_crafting = spawn_prefab_menu_crafting(
        world,
        prefab_window);
    zox_set_link(world, prefab_menu_crafting, FramePrefabLink, prefab_frame);
    // where a player puts what it crafts from, saved
    const entity craftspace = spawn_slots(world, prefab_character3_player, 10);
    slots_saved(world, craftspace, "craftspace");
    zox_add(craftspace, Craftspace);
}
