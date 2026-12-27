// a player's crouch toggle pressed (CrouchState's bit 2): holding a stick in while walking is awkward
static void crouch_toggled_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity skeleton = player3_crouches(world, get_input_action_player(world, it->entities[i]));
        if (skeleton) {
            zox_setm(skeleton, CrouchState, zox_getv(skeleton, CrouchState) ^ 2);
        }
    }
}
