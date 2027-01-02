// a dialogue window gone (after it pops out, dialogue_end_system): its player gets input back, other windows show again
//  - only from an active dialogue, a window deleted as a game ends leaves the player's state alone
void on_removed_dialogue_ui(iter* it) {
    ecs* world = it->world;
    for (int i = 0; i < it->count; i++) {
        const entity canvas = zox_get_parent(world, it->entities[i]);
        const entity player = zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
        if (!zox_valid(player) || zox_getv(player, PlayerState) != zox_player_state_dialogue_active) {
            continue;
        }
        zox_setv(player, PlayerState, zox_player_state_dialogue_end);
        entity_array_d* windows = zox_children_collect(world, canvas, zox_id(Window));      // Invisible moves them
        for (size_t j = 0; j < windows->size; j++) {
            if (windows->data[j] != it->entities[i]) {
                set_children_render_disabled(world, windows->data[j], 0);
            }
        }
        dispose_entity_array_d(windows);
    }
}
