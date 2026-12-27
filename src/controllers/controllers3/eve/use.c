// a player's use pressed: its character uses what it looks at (TriggerActionB: a door, talking)
//  - not every character does (zeland's bear uses nothing)
static void use_pressed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity player = get_input_action_player(world, it->entities[i]);
        const entity character2 = player2_plays(world, player);
        const entity character = character2 ? character2 : player3_acts_with(world, player);
        if (character && zox_has(character, TriggerActionB) && !zox_getv(character, TriggerActionB)) {
            zox_setv(character, TriggerActionB, 1);
        }
    }
}
