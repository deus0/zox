// in any state, the menus up too
void spawn_actions_huds_net(ecs* world) {
    add_input_action(world, zox_id(ActionPlayers), 1, 0);
    bind_key(world, zox_id(MapGlobal), zox_id(ActionPlayers), zox_key_TAB);
    bind_button(world, zox_id(MapGlobal), zox_id(ActionPlayers), zox_btn_select);
}
