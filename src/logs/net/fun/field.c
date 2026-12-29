// the keyboard goes to a new field once its text is there
void chat_field_focus(ecs* world, entity e) {
    if (!zox_valid(e)) {
        return;
    }
    if (!zox_valid(input_field_label(world, e))) {
        delay_event(world, &chat_field_focus, e, 0);
        return;
    }
    input_field_set_focus(world, e);
    zox_remove(e, ChatOpening);
}

// the keyboard is let go as it's gone (input_field_system)
static void chat_close(ecs* world, entity e) {
    const entity player = zox_get_link(world, e, PlayerLink);
    if (zox_valid(player)) {
        set_input_map(world, player, zox_id(MapChat), 0);
    }
    zox_delete(e);
}
