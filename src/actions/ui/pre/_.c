// a player's actionbar, saved
void add_player_actionbar(ecs* world, entity prefab) {
    const entity actionbar = spawn_slots(world, prefab, 10);
    slots_saved(world, actionbar, "actionbar");
    zox_add(actionbar, Actionbar);
    zox_add(actionbar, ClickOnTap);
    zox_add(actionbar, GivenFirst);
}
