// Enter says it and closes it. Said too much, it stays as it was typed
void chat_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_get_link(world, e, PlayerLink);
        char* text = input_field_value(world, e);
        zox_remove(e, TextInputSubmitted);
        if (!zox_valid(player) || chat_say(world, player, text)) {
            chat_close(world, e);
        }
        free(text);
    }
}

void zox_events_logsnet(ecs* world) {
    zox_on_add(chat_submit_event, [none] texts.TextInputSubmitted, [none] logsnet.ChatField);
}
