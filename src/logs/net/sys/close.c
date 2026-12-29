// a field closes as it loses the keyboard (Escape), on B, or as its player's character goes
void chat_close_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_get_link(world, e, PlayerLink);
        if (!zox_valid(player) || !zox_valid(zox_get_link(world, player, CharacterLink)) ||
            (!zox_has(e, ChatOpening) && input_field_focus != e) ||
            devices_get_pressed_this_frame(get_input_button(world, player, zox_id(ActionChatClose))))
        {
            chat_close(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(chat_close_system);
