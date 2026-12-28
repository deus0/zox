// a character asks to leave its talk (TriggerLeave): its process exits, as its window's close button does
//  - only while the player's in it: one still opening is let open, one ending ends
void leave_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, TriggerLeave);
        const entity player = zox_get_link(world, e, PlayerLink);
        const entity process = zox_get_link(world, e, DialogueProcess);
        if (zox_valid(player) && zox_valid(process) && zox_getv(player, PlayerState) == zox_player_state_dialogue_active) {
            request_node_exit(world, process);
        }
    }
}
