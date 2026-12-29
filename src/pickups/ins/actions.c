// the drop action: not in a menu, a key and a pad button no other action in play has
void spawn_actions_pickups(ecs* world) {
    add_input_action(world, zox_id(ActionDrop), 1, 0);
    bind_key(world, zox_id(MapGameplay), zox_id(ActionDrop), zox_key_g);
    bind_button(world, zox_id(MapGameplay), zox_id(ActionDrop), zox_btn_dpad_down);
}
