// T opens it. While it's open its text has the keyboard (MapText), and B closes it instead of what else it does
void spawn_actions_chat(ecs* world) {
    add_input_action(world, zox_id(ActionChat), 1, 0);
    add_input_action(world, zox_id(ActionChatClose), 1, 0);
    bind_key(world, zox_id(MapGameplay), zox_id(ActionChat), zox_key_t);
    zox_setv(zox_id(MapChat), InputMapPriority, 20);
    bind_button(world, zox_id(MapChat), zox_id(ActionChatClose), zox_btn_b);
}
