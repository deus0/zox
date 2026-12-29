// a player opens the line to type in, playing, one at a time
void chat_open_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity player = get_input_action_player(world, e);
        if (!devices_get_pressed_this_frame(button->value) || !zox_valid(player)) {
            continue;
        }
        const entity canvas = zox_get_link(world, player, CanvasLink);
        if (!zox_valid(canvas) || !zox_valid(zox_get_link(world, player, CharacterLink)) ||
            zox_get_child_by_id(world, canvas, zox_id(ChatField)))
        {
            continue;
        }
        delay_event(world, &chat_field_focus, spawn_chat_field(world, player, canvas), 0);
        set_input_map(world, player, zox_id(MapChat), 1);
    }
    zox_sys_on_end();
} zoxd_system(chat_open_system);
