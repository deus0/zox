uint get_label_player_element_links(ecs *world, const entity player, char *buffer, const uint size, uint index) {
    if (!zox_valid(player)) {
        index += snprintf(buffer + index, size - index, "! invalid player\n");
        return index;
    }
    entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(character)) {
        index += snprintf(buffer + index, size - index, "[%s] has invalid character\n", zox_get_name(player));
        return index;
    }
    index += snprintf(buffer + index, size - index, "[%s]'s elements [%i]\n", zox_get_name(character), zox_get_links_count(world, character, ElementLinks));
    int element_index = 0;
    zox_each_link(world, character, ElementLinks, element) {
        index += snprintf(buffer + index, size - index, " - [%i] %s\n", element_index++, zox_get_name(element));
    }
    return index;
}

int debug_can_jump(ecs *world, entity character, char buffer[], int buffer_size, int buffer_index) {
    if (!character) {
        return buffer_index;
    }
    byte can_jump = zox_getv(character, Grounded);
    int is_jump = zox_has(character, Jump) ? (int) (1000.0 * zox_getv(character, Jump)) : 0;
    // buffer_index += snprintf(buffer + buffer_index, buffer_size - buffer_index, " grounded [%i] movement_disabled [%i]", can_jump, movement_disabled);
    buffer_index += snprintf(buffer + buffer_index, buffer_size - buffer_index, " grounded [%i] jump [%i ms]", can_jump, is_jump);
    return buffer_index;
}
