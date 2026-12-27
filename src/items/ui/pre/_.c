// what a player carries, saved
void add_player_inventory(ecs* world, entity prefab) {
    const entity inventory = spawn_slots(world, prefab, 16);
    slots_saved(world, inventory, "inventory");
    zox_add(inventory, Inventory);
}
